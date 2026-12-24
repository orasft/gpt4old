# gpt4old

Упрощённый лёгкий форк [GPT4All](https://github.com/nomic-ai/gpt4all) / [orasft/gpt4all](https://github.com/orasft/gpt4all).

**Цель:** базовый локальный LLM-инференс для слабых машин. Без тяжёлого GUI, без обучения, с минимальными зависимостями.

## Что оставлено

- `gpt4all-backend` — ядро инференса (C++ + llama.cpp сабмодуль)
- `gpt4all-bindings/python` — Python-обвязка (основной способ использования)
- Минимальные общие файлы сборки

## Что удалено / отключено

- `gpt4all-chat` (Qt GUI, LocalDocs, тяжёлые зависимости)
- `gpt4all-training`
- Лишние CI, демо-гифы, документация по полному приложению
- По умолчанию отключены GPU-бэкенды (CUDA/Vulkan/Kompute) — только CPU

## Быстрый старт (рекомендуемый путь)

Пока репозиторий содержит только этот README. Для получения рабочего форка:

```bash
# Клонируем оригинал с сабмодулями
git clone --recurse-submodules https://github.com/orasft/gpt4all.git gpt4old-src
cd gpt4old-src

# Удаляем лишнее
rm -rf gpt4all-chat gpt4all-training .circleci .github/workflows gpt4all-lora-demo.gif roadmap.md
# (на Windows используйте rd /s /q)

# Копируем в этот репозиторий или пушим как отдельный
```

Либо склонируйте этот репозиторий и добавьте нужные каталоги вручную.

## Сборка для Windows (минимальная, только CPU)

### Требования
- Visual Studio 2022 (Desktop development with C++)
- CMake 3.23+
- Git (с поддержкой submodules)
- Python 3.10+

### Шаги

1. Клонируйте источник с сабмодулями (как выше).
2. Перейдите в бэкенд:

```powershell
cd gpt4all-backend
mkdir build
cd build

cmake .. -G "Visual Studio 17 2022" -A x64 `
  -DLLMODEL_CUDA=OFF `
  -DLLMODEL_VULKAN=OFF `
  -DLLMODEL_KOMPUTE=OFF `
  -DLLMODEL_ROCM=OFF

cmake --build . --config Release --parallel
```

3. Библиотеки появятся в `build/bin/Release` или аналогичном каталоге.
4. Для Python-bindings смотрите инструкции в `gpt4all-bindings/python` (сборка wheel или локальная установка).

### Замечания
- Для ещё более лёгкой сборки можно дополнительно отключить AVX2 через флаги GGML, если целевое Железо совсем старое.
- Модели — только GGUF (Q4_0, Q4_1 и совместимые квантизации).
- При проблемах с MSVC + IPO см. комментарии в оригинальном CMakeLists.txt.

## Лицензия

MIT (как у оригинала). Указывайте источник при использовании.

## Дальнейшие шаги

- Зафиксировать минимальный рабочий снимок исходников в этом репозитории.
- Добавить готовый скрипт сборки для Windows.
- Протестировать запуск на слабом CPU.
