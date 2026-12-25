# gpt4old

Лёгкий **CPU-only** форк [GPT4All](https://github.com/nomic-ai/gpt4all) для старых и маломощных компьютеров.

Проект оставляет только backend локального инференса и минимальные зависимости сборки. GUI, обучение моделей и GPU-бэкенды (CUDA, Vulkan, Kompute, ROCm) не включены.

## Первый прототип: gpt4old-cli

Лёгкое веб-приложение с чат-интерфейсом (CPU-only, без GPU).

### Быстрый старт

```bash
# 1. Клонируйте репозиторий
git clone https://github.com/orasft/gpt4old.git
cd gpt4old

# 2. Клонируйте llama.cpp (если не склонирован)
cd gpt4all-backend && mkdir -p deps
git clone --depth 1 https://github.com/ggerganov/llama.cpp.git deps/llama.cpp-mainline
cd ../..

# 3. Соберите
cd gpt4all-cli && mkdir build && cd build
cmake .. -DCMAKE_BUILD_TYPE=Release
cmake --build . --parallel

# 4. Скачайте модель (например, лёгкую 3B Q4)
#    https://huggingface.co/... (любая GGUF модель)

# 5. Запустите
./gpt4old-cli -m /path/to/model.gguf -p 8080
# Откройте http://localhost:8080 в браузере
```

### Параметры запуска

| Опция | Описание | По умолчанию |
|-------|----------|--------------|
| `-m <path>` | Путь к GGUF модели | обязательно |
| `-p <port>` | Порт HTTP-сервера | 8080 |
| `-t <n>` | Потоков CPU | все ядра |
| `-c <n>` | Размер контекста | 2048 |
| `-n <n>` | Макс. токенов в ответе | 256 |

## Что внутри

- `gpt4all-cli/` — веб-чат прототип (C++ + встроенный HTTP сервер)
- `gpt4all-backend/` — C++ backend, публичные заголовки и CMake-конфигурация
- `common/` — общие CMake-хелперы
- `.github/workflows/windows-build.yml` — сборка Windows x64 в CPU-only режиме и публикация портативного ZIP
- `BUILD_WINDOWS.md` — требования и локальная сборка для Windows
- `SETUP.md` — инструкции по дополнению репозитория исходниками
- `.gitmodules` — конфигурация сабмодуля `llama.cpp`

## Сборка

Backend использует CMake 3.23+ и собирает только CPU-варианты `cpu` и `cpu-avxonly`. GPU-бэкенды отключены по умолчанию. Подробные команды для Visual Studio 2022 — в [BUILD_WINDOWS.md](BUILD_WINDOWS.md).

## Лицензия

MIT, как у [исходного проекта](https://github.com/nomic-ai/gpt4all).
