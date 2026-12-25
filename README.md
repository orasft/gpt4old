# gpt4old

Лёгкий **CPU-only** форк [GPT4All](https://github.com/nomic-ai/gpt4all) для старых и маломощных компьютеров.

Проект оставляет только backend локального инференса и минимальные зависимости сборки. GUI, обучение моделей и GPU-бэкенды (CUDA, Vulkan, Kompute, ROCm) не включены.

> **Статус:** в репозитории пока нет полного набора исходников backend и Python-bindings. Инструкции по дополнению репозитория — в [SETUP.md](SETUP.md).

## Что внутри

- `gpt4all-backend/` — C++ backend, публичные заголовки и CMake-конфигурация.
- `common/` — общие CMake-хелперы.
- `.github/workflows/windows-build.yml` — сборка Windows x64 в CPU-only режиме и публикация портативного ZIP.
- `BUILD_WINDOWS.md` — требования и локальная сборка для Windows.
- `SETUP.md` — инструкции по дополнению репозитория исходниками.
- `.gitmodules` — конфигурация сабмодуля `llama.cpp`.

## Быстрый старт

```bash
git clone --recurse-submodules https://github.com/orasft/gpt4old.git
cd gpt4old
```

Для локальной сборки следуйте [BUILD_WINDOWS.md](BUILD_WINDOWS.md). Windows CI настроен на публикацию артефактов в [Actions](https://github.com/orasft/gpt4old/actions) и портативных архивов в [Releases](https://github.com/orasft/gpt4old/releases).

## Сборка

Backend использует CMake 3.23+ и собирает только CPU-варианты `cpu` и `cpu-avxonly`. GPU-бэкенды отключены по умолчанию; для CPU без AVX2 предусмотрен вариант `cpu-avxonly`. Подробные команды для Visual Studio 2022 — в [BUILD_WINDOWS.md](BUILD_WINDOWS.md).

## Лицензия

MIT, как у [исходного проекта](https://github.com/nomic-ai/gpt4all).
