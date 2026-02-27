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

- Сборка проекта через CMake
- Создание raw ICMP socket
- Запуск из терминала
- Проверка прав доступа

Пример вывода:

```

Raw socket created

````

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
│   └── main.cpp
└── build/
```

---

## Сборка проекта

Из корня проекта:

```bash
mkdir build
cd build
cmake ..
make

# Пересобрать и запустить (из корня проекта)
cmake --build build
sudo ./build/ping
```

После сборки появится бинарник:

```
build/ping
```

---

## Запуск

Raw sockets требуют root-прав.

Запуск:

```bash
cd build
sudo ./ping
```

Ожидаемый вывод:

```
Raw socket created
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

* [ ] Реализация ICMP Echo Request
* [ ] Расчёт checksum
* [ ] Отправка пакета через sendto()
* [ ] Получение ответа через recvfrom()
* [ ] RTT измерение
* [ ] Циклический ping
* [ ] TTL вывод
* [ ] Статистика как в ping
* [ ] Обработка аргументов командной строки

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

- sudo запуск работает и печатает Raw socket created

- Добавил warnings в CMake

- Сделал таймаут на recvfrom

- Написал функцию checksum()

- Отправил один Echo Request на 127.0.0.1 или на локальный роутер (проще отлаживать)

- Получил Echo Reply и вывел bytes, seq, ttl, time

---

## Пример будущего использования

```
sudo ./ping 8.8.8.8

PING 8.8.8.8:
64 bytes from 8.8.8.8: icmp_seq=1 ttl=57 time=12.3 ms
64 bytes from 8.8.8.8: icmp_seq=2 ttl=57 time=11.8 ms
```

---