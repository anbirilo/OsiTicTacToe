# Крестики-нолики онлайн — OsiTicTacToe

[![build-and-test](https://github.com/anbirilo/OsiTicTacToe/actions/workflows/build.yml/badge.svg)](https://github.com/anbirilo/OsiTicTacToe/actions/workflows/build.yml)

Командный проект: сетевая игра «Крестики-нолики» для двух игроков на **Qt 6 / C++17**.
Один игрок создаёт комнату, второй подключается по коду — с другого компьютера,
из другой сети или через интернет.

![Экран подключения](docs/connect.png)

![Ожидание соперника в комнате](docs/game.png)

![Игровой экран](docs/playing.png)

## Скачать

Готовая портативная сборка для **Windows x64** — на странице
[Releases](https://github.com/anbirilo/OsiTicTacToe/releases/latest).
Распакуйте архив и запустите `bin\tttclient.exe`: Qt устанавливать не нужно.
Для Linux и macOS соберите проект из исходников (см. раздел «Сборка»).

## Возможности

- Классическое поле 3×3 с проверкой ходов, победы и ничьей на сервере;
- комнаты с четырёхсимвольным кодом, быстрое автоматическое сопоставление игроков;
- чат внутри комнаты и системные сообщения;
- серия раундов: счёт сохраняется, первый ход чередуется, повторная игра — по готовности обоих;
- отдельный консольный сервер (`tttserver`) для игры через интернет и Docker-образ для VPS;
- запуск сервера прямо из GUI («Создать игру») для игры в локальной сети;
- тёмная тема, анимация наведения и подсветка победной линии;
- настройки по умолчанию из переменных окружения;
- кроссплатформенность: Windows, Linux, macOS.

## Соответствие требованиям ТЗ

| Требование | Где реализовано |
|---|---|
| Графический интерфейс | Qt Widgets: `src/client` (экраны подключения и игры, чат, поле на `QPainter`) |
| a. Сборка через CMake | `CMakeLists.txt`, `CMakePresets.json`, `scripts/build.ps1`, `scripts/build.sh` |
| b. Функции в динамической библиотеке | `tttcore` (`SHARED`): правила игры, состояние партии, протокол, конфигурация. На Windows — `tttcore.dll`, на Linux/macOS — `libtttcore.so`/`.dylib` |
| c. Unit-тесты | QtTest + CTest: 5 наборов в `tests/`, включая интеграционный тест реального TCP-сервера |
| d. Данные из переменных окружения | `TTT_SERVER_HOST`, `TTT_SERVER_PORT`, `TTT_PLAYER_NAME`, `TTT_ROOM`, `TTT_AUTOCONNECT`, `TTT_AUTOHOST`, `TTT_SERVER_BIND`; разбор в `tttcore/config.cpp`, покрыт тестами |
| e. Игра по сети | TCP + Qt Network (`QTcpServer`/`QTcpSocket`), выделенный сервер, комнаты, чат, игра с разных устройств и сетей |
| Кроссплатформенность | Только Qt и стандартный C++, CMake, GitHub Actions для Linux/Windows/macOS, отдельные инструкции сборки |

## Как это устроено

```mermaid
flowchart LR
    A["Клиент X<br/>Qt Widgets"] <-- "TCP, JSON-кадры" --> S["tttserver<br/>QTcpServer"]
    B["Клиент O<br/>Qt Widgets"] <-- "TCP, JSON-кадры" --> S
    S --> C[("tttcore<br/>правила и состояние")]
    A -. "динамическая библиотека" .-> C
    B -. "динамическая библиотека" .-> C
```

- Сервер авторитетен: клиент только отправляет ход, сервер проверяет очередь хода,
  занятость клетки, победу и счёт. Подделать поле или результат нельзя.
- Обмен идёт JSON-объектами с 4-байтовым префиксом длины; формат описан в
  [`docs/PROTOCOL.md`](docs/PROTOCOL.md).
- Одна и та же библиотека `tttcore` используется клиентом (для отрисовки и проверок),
  сервером (для арбитража) и тестами.
- Игровое состояние комнаты хранится в `GameSession`: доска, очередь хода, счёт,
  номер раунда, победитель и выигрышная линия.

## Требования

- **Qt 6.4+** с модулями Core, Gui, Widgets, Network, Test
  (проект собран и проверен на Qt **6.10.2**, MinGW 13.1);
- **CMake 3.22+**;
- компилятор с поддержкой **C++17**;
- Ninja (рекомендуется) или другой генератор CMake.

## Сборка

### Windows (Qt 6.10.2 MinGW)

```powershell
$env:QTDIR = "D:\Qt\6.10.2\mingw_64"
.\scripts\build.ps1
```

Скрипт сам добавит в `PATH` Qt, встроенный MinGW и Ninja, затем соберёт проект и
запустит тесты. Либо вручную:

```powershell
& "$env:QTDIR\bin\qt-cmake.bat" -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
```

Чтобы запускать `.exe` из проводника (без Qt Creator), скопируйте рядом с ними
Qt DLL и плагины:

```powershell
cmake --build build --target deploy
.\build\bin\tttclient.exe
```

Также проект открывается в Qt Creator как обычный CMake-проект.

### Linux

```bash
sudo apt update
sudo apt install -y build-essential cmake ninja-build qt6-base-dev
./scripts/build.sh
./build/bin/tttclient
```

Если Qt установлен в нестандартное место, укажите `CMAKE_PREFIX_PATH`
или используйте `qt-cmake` из поставки Qt.

### macOS

```bash
brew install qt cmake ninja
export CMAKE_PREFIX_PATH="$(brew --prefix qt)"
./scripts/build.sh
open build/bin/tttclient.app   # если приложение собрано как bundle
```

### Через CMake Presets

```bash
export QTDIR=/path/to/Qt/6.10.2/gcc_64     # Windows: $env:QTDIR = "..."
cmake --preset release
cmake --build --preset release
ctest --preset release
```

## Запуск игры

### Вариант 1. Два окна на одном компьютере

1. Первое окно: имя → **«Создать игру»**. Появится код комнаты, например `T7D2`.
2. Второе окно: адрес `127.0.0.1`, порт из первого окна (по умолчанию `4242`),
   код комнаты → **«Войти»**.
3. Игра началась: X ходит первым.

### Вариант 2. Локальная сеть (Windows + Linux)

1. Хост нажимает **«Создать игру»**. В подсказке под полем показан его адрес,
   например `192.168.1.42 (порт 4242)`.
2. Второй игрок вводит этот адрес и код комнаты.
3. Разрешите приложению входящие подключения в брандмауэре
   (Windows: «Брандмауэр Защитника Windows» → разрешить для `tttclient.exe`
   или `tttserver.exe`).

### Вариант 3. Разные сети (через интернет)

Нужен сервер с «белым» IP или проброс порта. Есть три рабочих сценария.

**A. Выделенный сервер на VPS**

```bash
# на сервере (Linux)
./tttserver -p 4242
```

- откройте TCP-порт `4242` в облачном firewall и в firewall ОС;
- оба игрока в клиенте указывают публичный IP сервера и порт `4242`;
- один создаёт комнату, второй вводит код.

**B. Docker на VPS**

```bash
docker build -t osi-ttt .
docker run -d --name osi-ttt -p 4242:4242 osi-ttt
docker logs -f osi-ttt
```

**C. Проброс порта дома или VPN**

- на роутере пробросьте внешний TCP-порт на компьютер-хост (порт из GUI);
- либо поднимите Radmin VPN / Tailscale / ZeroTier и используйте виртуальный IP —
  это самый простой способ играть из разных сетей без публичного IP.

Проверить доступность сервера можно с другого устройства:

```bash
# Linux/macOS
nc -vz <IP-сервера> 4242
# Windows PowerShell
Test-NetConnection <IP-сервера> -Port 4242
```

## Переменные окружения

Клиент читает настройки при запуске и подставляет их в поля. Сервер использует
`TTT_SERVER_PORT` и `TTT_SERVER_BIND`.

| Переменная | По умолчанию | Назначение |
|---|---|---|
| `TTT_SERVER_HOST` | `127.0.0.1` | адрес сервера в клиенте |
| `TTT_SERVER_PORT` | `4242` | порт сервера и клиента |
| `TTT_PLAYER_NAME` | имя пользователя ОС | имя игрока |
| `TTT_ROOM` | пусто | код комнаты, который подставляется в поле |
| `TTT_AUTOCONNECT` | `0` | `1/true/yes/on` — подключиться сразу после запуска (войти в `TTT_ROOM` или быстрая игра) |
| `TTT_AUTOHOST` | `0` | `1/true` — сразу запустить локальный сервер и создать комнату |
| `TTT_SERVER_BIND` | `0.0.0.0` | адрес прослушивания для `tttserver` |

Примеры:

```powershell
# Windows: клиент сразу подключается к внешнему серверу
$env:TTT_SERVER_HOST = "203.0.113.10"
$env:TTT_SERVER_PORT = "5000"
$env:TTT_PLAYER_NAME = "Аня"
$env:TTT_AUTOCONNECT = "1"
.\build\bin\tttclient.exe
```

```bash
# Linux: сервер на порту 5000
TTT_SERVER_PORT=5000 ./build/bin/tttserver

# два игрока на разных машинах: быстрый подбор соперника
TTT_SERVER_HOST=203.0.113.10 TTT_SERVER_PORT=5000 TTT_AUTOCONNECT=1 \
  TTT_PLAYER_NAME=Bob ./build/bin/tttclient
```

Неверные значения (например, порт `99999`) безопасно игнорируются и заменяются
значением по умолчанию — это покрыто unit-тестами.

## Тесты

```bash
ctest --test-dir build --output-on-failure
```

| Набор | Что проверяет |
|---|---|
| `tst_board` | все выигрышные линии, ничья, занятые клетки, границы индексов, JSON доски |
| `tst_gamesession` | очередь хода, счёт, чередование первого хода, серия раундов, сериализация |
| `tst_protocol` | префикс длины, склейка/фрагментация TCP-кадров, лимит 64 КиБ, битый JSON, UTF-8 |
| `tst_config` | значения по умолчанию, все переменные окружения, неверные порты, обрезка имени |
| `tst_server` | реальные TCP-клиенты: handshake, комнаты, `quick`, ходы, победа, чат, реванш, отключение |

Итог на эталонной сборке: **5/5 наборов, 100% passed**.

Отдельные тесты можно запускать с подробным отчётом:

```bash
./build/bin/tst_server -v2
./build/bin/tst_board -o board-results.txt,txt
```

## Структура проекта

```
.
├── CMakeLists.txt              # сборка всего проекта
├── CMakePresets.json
├── Dockerfile                  # сервер в контейнере
├── src/
│   ├── core/                   # ДИНАМИЧЕСКАЯ БИБЛИОТЕКА tttcore
│   │   ├── include/ttt/
│   │   │   ├── board.h         # доска и правило победы
│   │   │   ├── game_session.h  # состояние комнаты: ходы, счёт, раунды
│   │   │   ├── protocol.h      # JSON-кадры, парсер потока
│   │   │   ├── config.h        # переменные окружения
│   │   │   └── version.h
│   │   └── src/
│   ├── server/                 # tttserver + движок комнат
│   │   ├── game_server.h/.cpp  # QTcpServer, комнаты, арбитраж
│   │   └── main.cpp            # консольный сервер
│   └── client/                 # GUI-клиент
│       ├── mainwindow.h/.cpp   # экраны подключения и игры, чат
│       ├── boardwidget.h/.cpp  # отрисовка поля на QPainter
│       ├── networkclient.h/.cpp# QTcpSocket + сигналы
│       └── theme.h/.cpp        # тёмная тема QSS
├── tests/                      # QtTest + CTest
├── scripts/                    # сборка одной командой
├── docs/
│   ├── PROTOCOL.md             # описание сетевого протокола
│   ├── REPORT.md               # отчёт для сдачи
│   └── *.png                   # скриншоты
└── .github/workflows/build.yml # CI: Linux, Windows, macOS
```

## Установка и распространение

```bash
cmake --install build --prefix "$PWD/install"
```

На Windows указывайте абсолютный путь к папке установки: с относительным путём
`windeployqt` не сможет создать `qt.conf`.

На Windows установочный скрипт автоматически вызывает `windeployqt` и кладёт рядом
Qt DLL и плагины платформы, поэтому папку `install` можно передать на другой
компьютер. На Linux/macOS исполняемые файлы используют системный Qt; для переноса
на машину без Qt соберите пакет (CPack/AppImage) или установите зависимости.

## Разработка

- `tttclient --screenshot out.png` — служебный режим: сохранить снимок окна
  (использовался для скриншотов в документации).
- `TTT_AUTOHOST=1` удобно для демонстрации: приложение сразу поднимает сервер
  и показывает код комнаты.
- Комментарии в коде — на русском/английском, интерфейс — на русском.

## Команда

- `<ФИО>, группа <номер>` — клиент, GUI, документация;
- `<ФИО>, группа <номер>` — сервер, сеть, тесты.

> Заполните ФИО и группы перед сдачей. Проект допускает команду до двух человек.

## Лицензия

MIT — см. [`LICENSE`](LICENSE).
