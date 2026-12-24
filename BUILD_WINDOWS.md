# Сборка gpt4old для Windows (минимальная CPU)

## Предварительные требования

1. **Visual Studio 2022**
   - Workload: Desktop development with C++
   - Компоненты: MSVC, Windows 10/11 SDK, CMake tools

2. **Git for Windows** (с поддержкой submodules)

3. **CMake 3.23+** (обычно идёт с Visual Studio или отдельно)

4. **Python 3.10+** (для bindings)

## Получение исходников

Поскольку в этом репозитории пока только документация, клонируйте оригинал:

```powershell
git clone --recurse-submodules https://github.com/orasft/gpt4all.git
cd gpt4all
```

Для очистки (опционально, но рекомендуется):

```powershell
Remove-Item -Recurse -Force gpt4all-chat, gpt4all-training, .circleci
```

## Сборка бэкенда (только CPU)

Запускайте из **Developer PowerShell for VS 2022**:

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

При успешной сборке DLL будут в каталоге `bin\Release`.

## Известные проблемы

- **MSVC + IPO + WINDOWS_EXPORT_ALL_SYMBOLS** — может падать. В оригинале уже есть комментарий по этому. При необходимости отключите IPO в CMake.
- Отсутствие сабмодуля `llama.cpp-mainline` — обязательно клонируйте с `--recurse-submodules`.
- Для совсем старых CPU без AVX2 можно собрать вариант `cpu-avxonly` (уже есть в логике сборки).

## Python bindings

После сборки бэкенда перейдите в `gpt4all-bindings/python` и следуйте локальным инструкциям по сборке (обычно через `pip install -e .` после указания пути к собранным DLL).

## Минимальные системные требования для запуска

- Windows 10/11 x64
- CPU с поддержкой AVX (желательно AVX2)
- 8+ ГБ RAM (для моделей 7B Q4)
- Без обязательной видеокарты для CPU-режима
