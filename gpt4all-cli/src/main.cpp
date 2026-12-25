#include "llama.h"
#include "mini_http.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>
#include <sstream>
#include <mutex>
#include <thread>

static const char* HTML_PAGE = R"HTML(<!DOCTYPE html>
<html lang="ru">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>gpt4old — лёгкий чат</title>
<style>
  * { box-sizing: border-box; margin: 0; padding: 0; }
  body { font-family: 'Segoe UI', Tahoma, sans-serif; background: #1a1a2e; color: #e0e0e0; height: 100vh; display: flex; flex-direction: column; }
  header { background: #16213e; padding: 12px 20px; border-bottom: 1px solid #0f3460; display: flex; align-items: center; gap: 12px; }
  header h1 { font-size: 18px; color: #e94560; }
  header .status { font-size: 12px; color: #4ecca3; }
  #chat { flex: 1; overflow-y: auto; padding: 16px 20px; display: flex; flex-direction: column; gap: 10px; }
  .msg { max-width: 75%; padding: 10px 14px; border-radius: 12px; font-size: 14px; line-height: 1.5; white-space: pre-wrap; word-break: break-word; }
  .msg.user { align-self: flex-end; background: #0f3460; color: #fff; border-bottom-right-radius: 4px; }
  .msg.assistant { align-self: flex-start; background: #252540; color: #e0e0e0; border-bottom-left-radius: 4px; }
  .msg.system { align-self: center; background: transparent; color: #888; font-size: 12px; }
  #input-area { display: flex; gap: 8px; padding: 12px 20px; background: #16213e; border-top: 1px solid #0f3460; }
  #input { flex: 1; padding: 10px 14px; border: 1px solid #0f3460; border-radius: 8px; background: #1a1a2e; color: #e0e0e0; font-size: 14px; outline: none; }
  #input:focus { border-color: #e94560; }
  #send { padding: 10px 24px; border: none; border-radius: 8px; background: #e94560; color: #fff; font-size: 14px; cursor: pointer; }
  #send:hover { background: #ff6b8a; }
  #send:disabled { background: #555; cursor: not-allowed; }
  .typing::after { content: '...'; animation: dots 1s infinite; }
  @keyframes dots { 0%,20%{content:'...';} 40%{content:'..';} 60%,100%{content:'.';} }
</style>
</head>
<body>
<header>
  <h1>gpt4old</h1>
  <span class="status" id="status">загрузка...</span>
</header>
<div id="chat"></div>
<div id="input-area">
  <input id="input" type="text" placeholder="Введите сообщение..." autocomplete="off">
  <button id="send">Отправить</button>
</div>
<script>
const chat = document.getElementById('chat');
const input = document.getElementById('input');
const sendBtn = document.getElementById('send');
const status = document.getElementById('status');
function addMsg(text, cls) {
  const div = document.createElement('div');
  div.className = 'msg ' + cls;
  div.textContent = text;
  chat.appendChild(div);
  chat.scrollTop = chat.scrollHeight;
  return div;
}
async function checkStatus() {
  try {
    const r = await fetch('/status');
    const d = await r.json();
    status.textContent = d.model ? ('модель: ' + d.model + ' | контекст: ' + d.ctx + ' | потоков: ' + d.threads) : 'модель не загружена';
  } catch(e) { status.textContent = 'сервер недоступен'; }
}
async function sendMsg() {
  const text = input.value.trim();
  if (!text) return;
  input.value = '';
  sendBtn.disabled = true;
  addMsg(text, 'user');
  const typing = addMsg('', 'assistant');
  typing.innerHTML = '<span class="typing"></span>';
  try {
    const r = await fetch('/chat', { method: 'POST', headers: {'Content-Type': 'application/json'}, body: JSON.stringify({message: text}) });
    const d = await r.json();
    typing.textContent = d.response || '(пустой ответ)';
  } catch(e) { typing.textContent = 'Ошибка: ' + e.message; }
  chat.scrollTop = chat.scrollHeight;
  sendBtn.disabled = false;
  input.focus();
}
sendBtn.onclick = sendMsg;
input.onkeydown = e => { if (e.key === 'Enter') sendMsg(); };
checkStatus();
setInterval(checkStatus, 5000);
addMsg('Добро пожаловать в gpt4old! Задайте вопрос.', 'system');
</script>
</body>
</html>)HTML";

struct AppState {
    llama_model* model = nullptr;
    llama_context* ctx = nullptr;
    const llama_vocab* vocab = nullptr;
    llama_sampler* smpl = nullptr;
    llama_batch_ext* batch = nullptr;
    std::vector<llama_chat_message> messages;
    std::vector<char> formatted;
    int prev_len = 0;
    std::string model_path;
    int n_ctx = 2048;
    int n_threads = 4;
    int n_predict = 256;
    std::mutex mtx;
};

static void batch_set_tokens(llama_batch_ext* batch, const llama_token* tokens, int32_t n_tokens, llama_pos pos_0) {
    llama_batch_ext_clear(batch);
    for (int32_t i = 0; i < n_tokens; ++i) {
        const int32_t idx = llama_batch_ext_add_token(batch, 0, tokens[i]);
        const llama_pos pos = pos_0 + i;
        llama_batch_ext_set_pos(batch, idx, &pos);
    }
    llama_batch_ext_set_output_logits(batch, n_tokens - 1, true);
}

static std::string json_escape(const std::string& s) {
    std::string out;
    for (char c : s) {
        switch (c) {
            case '"': out += "\\\""; break;
            case '\\': out += "\\\\"; break;
            case '\n': out += "\\n"; break;
            case '\r': out += "\\r"; break;
            case '\t': out += "\\t"; break;
            default: out += c;
        }
    }
    return out;
}

static std::string extract_json_string(const std::string& body, const std::string& key) {
    std::string search = "\"" + key + "\"";
    size_t pos = body.find(search);
    if (pos == std::string::npos) return "";
    pos = body.find(':', pos + search.size());
    if (pos == std::string::npos) return "";
    pos = body.find('"', pos + 1);
    if (pos == std::string::npos) return "";
    size_t end = pos + 1;
    std::string result;
    while (end < body.size()) {
        if (body[end] == '\\' && end + 1 < body.size()) {
            char next = body[end + 1];
            if (next == 'n') result += '\n';
            else if (next == 't') result += '\t';
            else if (next == 'r') result += '\r';
            else if (next == '"') result += '"';
            else if (next == '\\') result += '\\';
            else result += next;
            end += 2;
        } else if (body[end] == '"') break;
        else { result += body[end]; end++; }
    }
    return result;
}

int main(int argc, char** argv) {
    AppState state;
    int port = 8080;

    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "-m") == 0 && i + 1 < argc) state.model_path = argv[++i];
        else if (strcmp(argv[i], "-p") == 0 && i + 1 < argc) port = std::atoi(argv[++i]);
        else if (strcmp(argv[i], "-t") == 0 && i + 1 < argc) state.n_threads = std::atoi(argv[++i]);
        else if (strcmp(argv[i], "-c") == 0 && i + 1 < argc) state.n_ctx = std::atoi(argv[++i]);
        else if (strcmp(argv[i], "-n") == 0 && i + 1 < argc) state.n_predict = std::atoi(argv[++i]);
        else if (strcmp(argv[i], "-h") == 0 || strcmp(argv[i], "--help") == 0) {
            printf("gpt4old-cli — лёгкий веб-чат для слабых машин (CPU-only)\n\n");
            printf("Использование: %s -m model.gguf [options]\n\n", argv[0]);
            printf("  -m <path>   Модель GGUF (обязательно)\n");
            printf("  -p <port>   Порт сервера (default: 8080)\n");
            printf("  -t <n>      Потоков CPU (default: все ядра)\n");
            printf("  -c <n>      Размер контекста (default: 2048)\n");
            printf("  -n <n>      Макс. токенов ответа (default: 256)\n");
            printf("  -h          Справка\n");
            return 0;
        }
    }

    if (state.model_path.empty()) {
        fprintf(stderr, "Ошибка: укажите модель: -m <path>\n");
        return 1;
    }

    if (state.n_threads <= 0) {
        state.n_threads = (int)std::thread::hardware_concurrency();
        if (state.n_threads <= 0) state.n_threads = 4;
    }

    llama_log_set([](enum ggml_log_level level, const char* text, void*) {
        if (level >= GGML_LOG_LEVEL_ERROR) fprintf(stderr, "%s", text);
    }, nullptr);

    llama_backend_init();

    llama_model_params model_params = llama_model_default_params();
    model_params.n_gpu_layers = 0;

    fprintf(stderr, "Загрузка модели: %s\n", state.model_path.c_str());
    state.model = llama_model_load_from_file(state.model_path.c_str(), model_params);
    if (!state.model) {
        fprintf(stderr, "Ошибка загрузки модели\n");
        return 1;
    }
    state.vocab = llama_model_get_vocab(state.model);

    llama_context_params ctx_params = llama_context_default_params();
    ctx_params.n_ctx = state.n_ctx;
    ctx_params.n_batch = state.n_ctx;
    ctx_params.n_threads = state.n_threads;
    ctx_params.n_threads_batch = state.n_threads;

    state.ctx = llama_init_from_model(state.model, ctx_params);
    if (!state.ctx) {
        fprintf(stderr, "Ошибка создания контекста\n");
        llama_model_free(state.model);
        return 1;
    }

    state.smpl = llama_sampler_chain_init(llama_sampler_chain_default_params());
    llama_sampler_chain_add(state.smpl, llama_sampler_init_min_p(0.05f, 1));
    llama_sampler_chain_add(state.smpl, llama_sampler_init_temp(0.8f));
    llama_sampler_chain_add(state.smpl, llama_sampler_init_dist(LLAMA_DEFAULT_SEED));

    state.batch = llama_batch_ext_init(state.ctx);
    state.formatted.resize(state.n_ctx);

    auto generate = [&](const std::string& prompt) -> std::string {
        std::string response;
        const bool is_first = llama_memory_seq_pos_max(llama_get_memory(state.ctx), 0) == -1;

        const int n_prompt = -llama_tokenize(state.vocab, prompt.c_str(), (int)prompt.size(), nullptr, 0, is_first, true);
        std::vector<llama_token> prompt_tokens(n_prompt);
        if (llama_tokenize(state.vocab, prompt.c_str(), (int)prompt.size(), prompt_tokens.data(), (int)prompt_tokens.size(), is_first, true) < 0) {
            return "(ошибка токенизации)";
        }

        const llama_token* tokens = prompt_tokens.data();
        int n_tokens = (int)prompt_tokens.size();
        int generated = 0;

        while (generated < state.n_predict) {
            int n_ctx_used = llama_memory_seq_pos_max(llama_get_memory(state.ctx), 0) + 1;
            if (n_ctx_used + n_tokens > state.n_ctx) break;

            batch_set_tokens(state.batch, tokens, n_tokens, n_ctx_used);
            if (llama_process(state.ctx, LLAMA_PROCESS_TYPE_DECODE, state.batch) != 0) break;

            llama_token new_tok = llama_sampler_sample(state.smpl, state.ctx, -1);
            if (llama_vocab_is_eog(state.vocab, new_tok)) break;

            char buf[256];
            int n = llama_token_to_piece(state.vocab, new_tok, buf, sizeof(buf), 0, true);
            if (n > 0) response.append(buf, n);

            tokens = &new_tok;
            n_tokens = 1;
            generated++;
        }
        return response;
    };

    const char* tmpl = llama_model_chat_template(state.model, nullptr);

    MiniHttpServer server;
    server.start(port, [&](const std::string& path, const std::map<std::string, std::string>&, const std::string& body) -> std::string {
        if (path == "/" || path == "/index.html") return HTML_PAGE;
        if (path == "/status") {
            std::string name = state.model_path;
            size_t sl = name.find_last_of("/\\");
            if (sl != std::string::npos) name = name.substr(sl + 1);
            return "{\"model\":\"" + json_escape(name) + "\",\"ctx\":" + std::to_string(state.n_ctx) + ",\"threads\":" + std::to_string(state.n_threads) + "}";
        }
        if (path == "/chat" && !body.empty()) {
            std::string user_msg = extract_json_string(body, "message");
            if (user_msg.empty()) return "{\"response\":\"(пустое сообщение)\"}";

            std::lock_guard<std::mutex> lock(state.mtx);
            state.messages.push_back({"user", strdup(user_msg.c_str())});

            int new_len = llama_chat_apply_template(tmpl, state.messages.data(), state.messages.size(), true, state.formatted.data(), (int)state.formatted.size());
            if (new_len > (int)state.formatted.size()) {
                state.formatted.resize(new_len);
                new_len = llama_chat_apply_template(tmpl, state.messages.data(), state.messages.size(), true, state.formatted.data(), (int)state.formatted.size());
            }
            if (new_len < 0) return "{\"response\":\"(ошибка шаблона)\"}";

            std::string prompt(state.formatted.begin() + state.prev_len, state.formatted.begin() + new_len);
            std::string response = generate(prompt);

            state.messages.push_back({"assistant", strdup(response.c_str())});
            state.prev_len = llama_chat_apply_template(tmpl, state.messages.data(), state.messages.size(), false, nullptr, 0);

            for (auto& m : state.messages) { free(const_cast<char*>(m.content)); }
            state.messages.clear();
            state.prev_len = 0;

            return "{\"response\":\"" + json_escape(response) + "\"}";
        }
        return "{\"error\":\"not found\"}";
    });

    if (!server.is_running()) {
        fprintf(stderr, "Не удалось запустить сервер на порту %d\n", port);
        return 1;
    }

    printf("gpt4old запущен!\nОткройте в браузере: http://localhost:%d\nМодель: %s | Контекст: %d | Потоков: %d\n", port, state.model_path.c_str(), state.n_ctx, state.n_threads);

    while (true) std::this_thread::sleep_for(std::chrono::seconds(1));
    return 0;
}
