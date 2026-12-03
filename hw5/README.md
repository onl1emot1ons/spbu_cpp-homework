# ДЗ 5. HTTP-клиент и сервер на WinSock2

## Запуск в CLion

1. Открой папку `hw5` как проект CMake. Запусти `http_client` без аргументов. В консоли появятся IP-адрес `example.com`, строка статуса HTTP, заголовки и HTML страницы.
2. Для `http_server` в **Run → Edit Configurations…** укажи `www` в **Program arguments**, а папку `hw5` в **Working directory**. Запусти сервер и оставь его работающим.
3. Открой [главную страницу](http://127.0.0.1/) или [Сетевой уголок](http://127.0.0.1/retro.html). По [адресу отсутствующего файла](http://127.0.0.1/missing.html) сервер вернёт статус 404 и покажет страницу ошибки.

## Как проходит запрос

- **Клиент** вызывает `getaddrinfo` для поиска IPv4-адресов сайта, берёт первый адрес и один раз вызывает `connect`. Он отправляет текст `GET /` с HTTP-заголовками и печатает каждую порцию ответа, которую возвращает `recv`.
- **Сервер** вызывает `bind`, чтобы занять адрес и порт, затем `listen`, чтобы начать принимать подключения. Каждый `accept` возвращает отдельный клиентский сокет. С ним работает отдельный поток, пока основной поток ждёт следующего подключения.
- **Обработчик** `reply` читает заголовки до пустой строки и берёт путь из первой строки. `site_file` в `site_path.h` переводит его в путь на диске и проверяет границы корневой папки. Для `/` используется `index.html`.
- **Ответ** содержит статус, длину тела в байтах и содержимое файла. Если файл не найден, сервер берёт тело из `404.html`. Функция `send_all` в одноимённом заголовочном файле повторяет `send`, пока все байты не переданы или не произошла ошибка.

## Тесты корректности

- [`check_paths`](tests/check_paths.cpp) — отдельная цель CMake. Проверяет, что путь внутри `www` разрешён, а путь в соседней папке `www_other` отклоняется. При успехе выводит `Root boundary checks (OK)`.
- [`check_http.ps1`](tests/check_http.ps1) — проверяет ответы `200 → 404 → 200` за один запуск сервера, совпадение байтов HTML и бинарного файла и работу двух клиентов одновременно. Для теста отсутствующего файла в `www` оставляют свободным имя `missing.html`.

Для HTTP-тестов оставь `http_server` запущенным с корнем `www`. В отдельном окне PowerShell из папки `hw5` выполни:

```powershell
.\tests\check_http.ps1
```

### Debug с AddressSanitizer

Проверенная конфигурация для Windows использует CMake 4.3 и Visual Studio Build Tools 2026 с поддержкой AddressSanitizer. Выполни команды из папки `hw5` в Developer PowerShell for Visual Studio, где доступны `cmake` и библиотеки MSVC.

```powershell
cmake -S . -B build-asan -G 'Visual Studio 18 2026' -A x64 `
    '-DCMAKE_CXX_STANDARD=17' `
    '-DCMAKE_CXX_FLAGS=/DWIN32 /D_WINDOWS /W3 /GR /EHsc /DNOMINMAX' `
    '-DCMAKE_CXX_FLAGS_DEBUG=/Zi /Od /Ob0 /D_DEBUG /fsanitize=address' `
    '-DCMAKE_EXE_LINKER_FLAGS_DEBUG=/DEBUG /INCREMENTAL:NO'
cmake --build build-asan --config Debug
.\build-asan\Debug\check_paths.exe
.\build-asan\Debug\http_server.exe .\www
```

После запуска сервера выполни `check_http.ps1` во втором окне PowerShell. Для ручной проверки клиентской сборки запусти `.\build-asan\Debug\http_client.exe`.
