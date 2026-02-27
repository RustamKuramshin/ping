# ping

Учебный проект: реализация упрощённого аналога утилиты `ping` на C++.

Проект разрабатывается на **macOS** с использованием **CLion + CMake + C++20**.

Цель проекта — изучение:
- raw sockets
- протокола ICMP
- сетевого программирования на C++
- POSIX API
- CMake

---

## Текущий статус

Сейчас реализовано:

- ICMP Echo Request + checksum
- sendto() / recvfrom() (с таймаутом)
- RTT измерение
- Циклический ping
- TTL вывод
- Статистика как в ping
- Обработка аргументов командной строки

Пример вывода:

```
PING 8.8.8.8 (8.8.8.8): 56 data bytes
64 bytes from 8.8.8.8: icmp_seq=0 ttl=57 time=12.345 ms
```

---

## Требования

- macOS
- clang / AppleClang
- CMake >= 3.20
- root-доступ (для raw sockets)

Проверка:

```bash
clang++ --version
cmake --version
````

---

## Структура проекта

```
ping/
├── CMakeLists.txt
├── src/
│   ├── main.cpp
│   ├── ping.cpp
│   ├── icmp.cpp
│   └── ...
└── tests/
    ├── checksum_test.cpp
    └── icmp_packet_test.cpp
```

---

## Сборка проекта

Из корня проекта:

```bash
cmake -S . -B cmake-build-debug
cmake --build cmake-build-debug --target ping
```

После сборки появится бинарник:

```
cmake-build-debug/ping
```

---

## Запуск

Raw sockets требуют root-прав.

Запуск:

```bash
sudo ./cmake-build-debug/ping 8.8.8.8
```

Ожидаемый вывод:

```
PING 8.8.8.8 (8.8.8.8): 56 data bytes
64 bytes from 8.8.8.8: icmp_seq=0 ttl=57 time=12.345 ms
```

Без root-прав будет ошибка:

```
socket: Operation not permitted
```

---

## Используемые технологии

* C++20
* POSIX sockets API
* ICMP protocol
* CMake
* AppleClang

---

## Компиляция

Компилятор:

```
Apple clang 17+
```

Флаги компиляции:

```
-Wall -Wextra -Wpedantic
```

Стандарт языка:

```
C++20
```

---

## Планы развития

Планируемые шаги:

* [x] Реализация ICMP Echo Request
* [x] Расчёт checksum
* [x] Отправка пакета через sendto()
* [x] Получение ответа через recvfrom()
* [x] RTT измерение
* [x] Циклический ping
* [x] TTL вывод
* [x] Статистика как в ping
* [x] Обработка аргументов командной строки

### Что сделать дальше (следующий минимальный “ping”)

- Сформировать ICMP Echo Request (тип 8, код 0)

- Посчитать checksum по ICMP пакету

- sendto() на адрес назначения

- recvfrom() ответ и распарсить ICMP Echo Reply (тип 0)

- Измерить RTT через std::chrono

- Полезные “настройки” сокета на старте

- таймаут на чтение (чтобы recvfrom не висел вечно):

- setsockopt(sock, SOL_SOCKET, SO_RCVTIMEO, ...)

- (опционально) TTL:

- setsockopt(sock, IPPROTO_IP, IP_TTL, ...)

### Мини-чеклист, чтобы не застрять

- sudo запуск работает и отправляет/получает Echo Request/Reply

- Добавил warnings в CMake

- Сделал таймаут на recvfrom

- Написал функцию checksum()

- Отправил один Echo Request на 127.0.0.1 или на локальный роутер (проще отлаживать)

- Получил Echo Reply и вывел bytes, seq, ttl, time

---

## Пример будущего использования

```
sudo ./cmake-build-debug/ping -c 2 8.8.8.8

PING 8.8.8.8 (8.8.8.8): 56 data bytes
64 bytes from 8.8.8.8: icmp_seq=0 ttl=57 time=12.3 ms
64 bytes from 8.8.8.8: icmp_seq=1 ttl=57 time=11.8 ms
```

---