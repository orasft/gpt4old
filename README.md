# gpt4old

Упрощённый **независимый** лёгкий форк GPT4All для слабых машин.

Оставлены только ядро (`gpt4all-backend`) + Python-bindings + минимальные зависимости (llama.cpp как сабмодуль).

## Структура

- `gpt4all-backend/` — бэкенд инференса (C++ + llama.cpp)
- `common/` — общие CMake-хелперы
- `.github/workflows/windows-build.yml` — CI-сборка Windows CPU-only
- `.gitmodules` — только llama.cpp

## Быстрый старт

```bash
git clone --recurse-submodules https://github.com/orasft/gpt4old.git
cd gpt4old
# Далее следуйте BUILD_WINDOWS.md или запускайте Actions
```

## Сборка Windows

См. `BUILD_WINDOWS.md` или вкладку Actions.

## Лицензия

MIT. Источник: nomic-ai/gpt4all.
