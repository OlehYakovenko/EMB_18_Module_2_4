# EMB-18 — Module 2.4: Hardware Interrupts and Debouncing

## Опис проєкту

Практична робота курсу Embedded Development від Beetroot Academy.

Мета проєкту — дослідити апаратні переривання GPIO, брязкіт контактів механічної кнопки, програмні методи Debounce та вплив апаратного RC-фільтра.

## Hardware

- ESP32-S3
- Breadboard
- Push button
- 10 kΩ pull-up resistor
- 100 Ω resistor
- 100 nF ceramic capacitor (104)
- Jumper wires
- UNI-T UT33C+ multimeter

## Software

- C
- ESP-IDF
- PlatformIO
- Visual Studio Code
- Git

## Project Configuration

| Parameter | Value |
|---|---|
| Board | rymcu-esp32-s3-devkitc-1 |
| Framework | ESP-IDF |
| Button GPIO | GPIO5 |
| Supply voltage | 3.3 V |
| Button logic | Active LOW |
| Interrupt trigger | Falling Edge |
| Debounce threshold | 50 ms |
| Polling interval | 10 ms |
| Serial baud rate | 115200 |

## Tasks

| Task | Description |
|---|---|
| [Task 01](task01-no-debounce/) | GPIO interrupts without debounce |
| [Task 02](task02-time-based/) | Time-based debounce |
| [Task 03](task03-state-based/) | State-based debounce |
| [Task 04](task04-polling/) | Polling-based finite state machine |
| [Task 05](task05-hardware-debounce/) | Hardware RC debounce experiments |
| [Task 06](results/comparison.md) | Comparative analysis |

## Experimental Results

Для кожного методу проведено два експерименти: 20 фізичних натискань без RC-фільтра та 20 натискань із RC-фільтром.

| Method | Without RC | With RC | Extra events without RC | Extra events with RC |
|---|---:|---:|---:|---:|
| No Debounce | 21 | 113 | 1 | 93 |
| Time-based | 21 | 40 | 1 | 20 |
| State-based | 20 | 20 | 0 | 0 |
| Polling FSM | 20 | 20 | 0 | 0 |

## Key Findings

- Обробка GPIO без Debounce призводить до надлишкових спрацювань.
- Time-based Debounce фільтрує короткі повторні переривання, але не враховує фізичний стан кнопки.
- State-based Debounce забезпечив коректну реєстрацію всіх натискань у проведених тестах.
- Polling FSM показав аналогічний результат без використання апаратних переривань.
- У дослідженій конфігурації RC-фільтр збільшив кількість надлишкових переривань.
- Імовірна причина — нестабільність сигналу при проходженні порогу перемикання GPIO під час заряджання конденсатора. Гіпотеза потребує перевірки осцилографом.

## Build and Run

Кожне програмне завдання є окремим PlatformIO-проєктом.

Відкрити відповідну директорію завдання в PlatformIO або вибрати потрібний Project Environment.

Компіляція:

`pio run`

Завантаження прошивки:

`pio run -t upload`

Відкриття Serial Monitor:

`pio device monitor -b 115200`

## Documentation

- [Hardware Debounce](task05-hardware-debounce/README.md)
- [Comparative Analysis](results/comparison.md)
- [Experimental Logs Without RC](results/without-rc/)
- [Experimental Logs With RC](results/with-rc/)

## Conclusion

За результатами експериментів State-based Debounce та Polling FSM виявилися найбільш ефективними методами для дослідженої конфігурації.

Обидва методи забезпечили співвідношення 1:1 між фізичними та зареєстрованими натисканнями.

Результати обмежені умовами проведених експериментів. Фактична затримка реакції та форма електричного сигналу окремо не вимірювалися.
