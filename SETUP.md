# Настройка независимого репозитория

Текущий репозиторий содержит структуру, CI и минимальные файлы. Для полной работоспособности нужно один раз залить исходники бэкенда.

## Быстрый способ (локально)

```powershell
# Клонируем этот репозиторий
git clone --recurse-submodules https://github.com/orasft/gpt4old.git
cd gpt4old

# Клонируем оригинал во временную папку
git clone --recurse-submodules --depth 1 https://github.com/orasft/gpt4all.git ../gpt4all-tmp

# Копируем только нужное
Copy-Item -Recurse ../gpt4all-tmp/gpt4all-backend/src gpt4all-backend/
Copy-Item -Recurse ../gpt4all-tmp/gpt4all-backend/include gpt4all-backend/
Copy-Item ../gpt4all-tmp/gpt4all-backend/CMakeLists.txt gpt4all-backend/
Copy-Item ../gpt4all-tmp/gpt4all-backend/llama.cpp.cmake gpt4all-backend/
Copy-Item ../gpt4all-tmp/gpt4all-backend/README.md gpt4all-backend/

# Очищаем временное
Remove-Item -Recurse -Force ../gpt4all-tmp

# Коммитим и пушим
git add gpt4all-backend/
git commit -m "Add full backend sources for independent build"
git push
```

После этого Actions-сборка будет работать на локальных исходниках.
