# HeatLogic ESP

**Open Source Smart Heating Controller based on ESP32**

Интеллектуальная система управления электрическим отоплением на базе ESP32 с PID-регулированием температуры помещения, адаптивным управлением мощностью нагревательных элементов, беспроводным комнатным термостатом и интеграцией с системами умного дома через MQTT.

**Project status:** Real-world testing and development.

---

## 🇷🇺 О проекте

HeatLogic ESP — открытый проект контроллера отопления, предназначенный для автоматического управления электрическим котлом или другой системой отопления с несколькими нагревательными элементами.

Основная идея проекта — поддерживать заданную температуру помещения, самостоятельно рассчитывая необходимую температуру теплоносителя и регулируя количество работающих нагревательных элементов.

Система построена на двух микроконтроллерах ESP32:

- **Main Controller** — основной контроллер отопления ESP32-WROOM-32.
- **Room Panel** — беспроводной комнатный термостат на базе CYD ESP32-2432S028 с цветным сенсорным дисплеем.

Контроллеры обмениваются данными по Bluetooth Classic (SPP). Основные алгоритмы управления отоплением выполняются на главном контроллере.

### Основные возможности

- Автоматический режим AUTO с PID-регулированием температуры помещения.
- Ручной режим MANUAL с непосредственной установкой температуры теплоносителя.
- Адаптивное управление количеством включённых нагревательных элементов.
- Управление тремя ступенями нагрева.
- Контроль температуры теплоносителя с помощью DS18B20.
- Передача комнатной температуры от беспроводного пульта.
- Резервный источник комнатной температуры через MQTT.
- Сохранение комнатной уставки в энергонезависимой памяти.
- Подключение к Wi-Fi.
- Управление и мониторинг через MQTT.
- Интеграция с системами умного дома, включая MajorDoMo.
- Веб-интерфейс для настройки сети и мониторинга.
- Обновление прошивки по OTA.
- Защита от перегрева и неисправности датчика температуры.
- Автоматическая регулировка яркости дисплея комнатного пульта по освещённости (при использовании соответствующей версии прошивки).

---

## Архитектура системы

### 1. Основной контроллер

Аппаратная платформа: **ESP32-WROOM-32**.

Основной контроллер выполняет:
- измерение температуры теплоносителя;
- вычисление требуемой температуры теплоносителя в режиме AUTO;
- PID-регулирование;
- адаптивное управление мощностью;
- управление релейными выходами;
- взаимодействие с комнатным пультом;
- обмен данными с системой умного дома через MQTT;
- контроль аварийных ситуаций.

### 2. Комнатный термостат

Аппаратная платформа: **ESP32-2432S028 (CYD, Cheap Yellow Display)**.

Комнатный пульт оснащён:
- цветным сенсорным дисплеем 2,8 дюйма;
- сенсорной панелью XPT2046;
- датчиком температуры DS18B20;
- фоторезистором для измерения освещённости;
- модулем Wi-Fi и Bluetooth.

Пульт отображает:
- текущую температуру помещения;
- заданную температуру помещения;
- текущую температуру теплоносителя;
- заданную температуру теплоносителя;
- количество работающих ступеней нагрева;
- состояние связи и контроллера.

Комнатный пульт передаёт температуру помещения и заданную температуру основному контроллеру по Bluetooth.

### 3. Связь между контроллерами

Используется Bluetooth Classic SPP.

Параметры подключения:
- Имя Bluetooth-устройства: `Boiler_Thermostat`
- PIN: `2468`

Основной контроллер работает как Bluetooth-сервер, комнатный пульт — как клиент.

---

## Алгоритмы управления отоплением

### AUTO — автоматический режим

В автоматическом режиме пользователь задаёт желаемую температуру помещения.

Основной контроллер получает текущую комнатную температуру и рассчитывает требуемую температуру теплоносителя с помощью PID-регулятора.

Полученная уставка передаётся алгоритму управления нагревательными элементами.

Для устойчивой работы используются:
- фильтрация комнатной температуры;
- сглаживание измерений;
- ограничение скорости изменения уставки теплоносителя;
- зона нечувствительности PID.

### MANUAL — ручной режим

В ручном режиме пользователь непосредственно задаёт температуру теплоносителя с помощью энкодера основного контроллера.

PID-регулятор не изменяет ручную уставку.

### Адаптивное управление мощностью

Система управляет тремя ступенями нагрева.

Алгоритм учитывает:
- разницу между текущей и заданной температурой теплоносителя;
- скорость изменения температуры;
- прекращение роста температуры;
- снижение температуры при недостаточной мощности.

Если текущей мощности недостаточно для продолжения нагрева, контроллер может постепенно подключить дополнительную ступень.

Все три нагревательных элемента в текущей конфигурации имеют одинаковую мощность — 2 кВт.

Общая установленная мощность: 6 кВт.

Алгоритм предназначен для адаптации мощности к реальным условиям отопления. Его параметры могут потребовать настройки после установки на конкретную систему.

---

## Аппаратная часть

### Основной контроллер ESP32-WROOM-32

| Компонент | Подключение |
|---|---|
| DS18B20 теплоносителя | GPIO4 |
| Реле ступени 1 | GPIO25 |
| Реле ступени 2 | GPIO26 |
| Реле ступени 3 | GPIO27 |
| Энкодер S1 | GPIO32 |
| Энкодер S2 | GPIO33 |
| Кнопка энкодера | GPIO13 |
| Кнопка настройки Wi-Fi | GPIO16 |
| OLED SDA | GPIO21 |
| OLED SCL | GPIO22 |

Для DS18B20 используется подтягивающий резистор 4,7 кОм между DATA и 3,3 В.

Релейные выходы работают по логике Active HIGH.

### Комнатный пульт CYD ESP32-2432S028

| Компонент | Подключение |
|---|---|
| DS18B20 помещения | GPIO27 |
| Подсветка дисплея | GPIO21 |
| TFT MOSI | GPIO13 |
| TFT MISO | GPIO12 |
| TFT SCLK | GPIO14 |
| TFT CS | GPIO15 |
| TFT DC | GPIO2 |
| Touch CLK | GPIO25 |
| Touch MOSI | GPIO32 |
| Touch MISO | GPIO39 |
| Touch CS | GPIO33 |
| Touch IRQ | GPIO36 |
| Фоторезистор | GPIO34 |

Дисплей использует драйвер ST7789, сенсорная панель — XPT2046.

Для датчика DS18B20 также необходим подтягивающий резистор 4,7 кОм между DATA и 3,3 В.

**Примечание:** перед сборкой необходимо сверить распиновку с конкретной ревизией платы и используемыми прошивками.

---

## Программное обеспечение

### Актуальные версии прошивок

| Устройство | Файл | Версия |
|---|---|---|
| Основной контроллер | `thermostat_ESP32_v4.7.ino` | v4.7 |
| Комнатный пульт | `CYD_room_thermostat_BT_v1.7.ino` | v1.7 |

Версии указаны для текущей конфигурации проекта. По мере развития они будут обновляться.

### Необходимые библиотеки

**Основной контроллер:**
- OneWire
- DallasTemperature
- PubSubClient
- U8g2
- ESP32 Arduino Core

**Комнатный пульт:**
- Adafruit GFX Library
- Adafruit ST7735 and ST7789 Library
- XPT2046_Touchscreen
- OneWire
- DallasTemperature
- ESP32 Arduino Core

BluetoothSerial, Wi-Fi, Preferences, WebServer и ArduinoOTA входят в ESP32 Arduino Core.

Для сборки необходимо установить Arduino IDE и соответствующий пакет плат ESP32.

---

## Подключение Wi-Fi

Основной контроллер имеет режим первоначальной настройки Wi-Fi.

Для его запуска:

1. Отключить питание контроллера.
2. Замкнуть GPIO16 на GND.
3. Включить питание.
4. Подключиться к Wi-Fi сети `WiFi Config`.
5. Открыть в браузере IP-адрес, указанный в Serial Monitor.
6. Ввести параметры сети и MQTT-брокера.
7. Сохранить настройки и перезапустить контроллер.

Точка доступа настройки в текущей версии открытая, без пароля.

Скорость Serial Monitor: **115200 бод**.

---

## MQTT и интеграция с умным домом

Контроллер поддерживает обмен данными через MQTT.

Входящие топики:

| Топик | Назначение |
|---|---|
| `boiler/room/temperature/current` | Текущая температура помещения |
| `boiler/room/temperature/set` | Заданная температура помещения |
| `boiler/heating/disable` | Запрет или разрешение нагрева |

Исходящие топики:

| Топик | Назначение |
|---|---|
| `boiler/room/temperature/saved` | Сохранённая комнатная уставка |
| `boiler/room/temperature/controller_current` | Температура помещения, используемая контроллером |
| `boiler/control/mode` | Режим AUTO/MANUAL |
| `boiler/water/temperature/current` | Текущая температура теплоносителя |
| `boiler/water/temperature/set` | Заданная температура теплоносителя |
| `boiler/heating/power` | Количество активных ступеней |
| `boiler/status` | Состояние запрета нагрева |
| `boiler/uptime` | Время работы контроллера |
| `boiler/network/ip` | IP-адрес контроллера |

Формат данных — обычные текстовые значения.

Комнатная уставка: от 5 до 35 °C.

Комнатная температура передаётся числовым значением в градусах Цельсия.

В текущей версии комнатный пульт имеет приоритет над MQTT как источник комнатной температуры. MQTT используется как резервный источник при потере связи с пультом.

Контроллер поддерживает интеграцию с MajorDoMo и другими системами умного дома, способными работать с MQTT.

**Ограничения текущей версии:**
- MQTT-аутентификация по логину и паролю пока не реализована.
- MQTT Discovery для Home Assistant не реализован.
- Топик `boiler/heating/disable` используется как для приёма команды, так и для публикации состояния.

---

## Безопасность

**ВНИМАНИЕ! Работа с электрическим котлом связана с опасным напряжением и высокой электрической мощностью.**

В текущей конфигурации используются три нагревательных элемента мощностью по 2 кВт. Общая мощность составляет 6 кВт.

Программная часть проекта не заменяет аппаратные средства защиты.

При сборке системы необходимо предусмотреть:
- автоматические выключатели соответствующего номинала;
- УЗО или дифференциальную защиту;
- защитное заземление;
- контакторы, рассчитанные на соответствующую нагрузку;
- независимый аппаратный термостат аварийного перегрева;
- защиту от перегрузки и короткого замыкания;
- надёжную изоляцию и защиту соединений.

Релейные модули, подключённые непосредственно к GPIO ESP32, не предназначены для коммутации силовой нагрузки 6 кВт без соответствующей силовой аппаратуры.

Монтаж силовой части должен выполнять квалифицированный специалист.

Не используйте программную защиту как единственный способ предотвращения перегрева.

---

## Текущий статус проекта

Проект находится на стадии испытаний в реальной отопительной системе.

Основные функции реализованы:
- обмен данными между ESP32;
- передача комнатной температуры;
- управление режимами AUTO/MANUAL;
- PID-регулирование;
- адаптивное управление ступенями нагрева;
- Wi-Fi и MQTT;
- интеграция с системой умного дома.

В дальнейшем планируется:
- дальнейшая настройка алгоритмов PID;
- оптимизация адаптивного управления мощностью;
- развитие мониторинга и диагностики;
- расширение MQTT-интерфейса;
- улучшение документации и схем подключения.

---

## Лицензия

Проект распространяется под лицензией MIT.

Перед использованием ознакомьтесь с условиями лицензии в файле `LICENSE`.

---

## 🇬🇧 English

# HeatLogic ESP — Open Source Smart Heating Controller

HeatLogic ESP is an open-source smart heating controller based on ESP32 microcontrollers.

The system is designed to control electric heating systems using room-temperature PID regulation and adaptive multi-stage heating power control.

### System architecture

The project consists of two ESP32 devices:

**Main Controller — ESP32-WROOM-32**
- Water temperature monitoring.
- PID room-temperature regulation.
- Adaptive heating power control.
- Three relay outputs.
- Wi-Fi and MQTT connectivity.
- OTA firmware updates.
- Safety monitoring.

**Room Panel — ESP32-2432S028 (CYD)**
- 2.8-inch color touchscreen.
- DS18B20 room temperature sensor.
- Bluetooth Classic communication.
- Room temperature setpoint adjustment.
- Heating system status display.
- Automatic display brightness control in supported firmware versions.

### Main features

- AUTO and MANUAL operating modes.
- PID-based room temperature control.
- Adaptive three-stage heating control.
- DS18B20 temperature sensors.
- Bluetooth Classic SPP communication.
- Wi-Fi connectivity.
- MQTT smart home integration.
- MajorDoMo compatibility.
- Web-based configuration and monitoring.
- OTA firmware updates.
- Overtemperature and sensor fault protection.

### Heating control

In AUTO mode, the controller calculates the required water temperature based on room temperature and the user-defined room setpoint.

The PID controller includes input filtering, a deadband and output rate limiting.

An adaptive heating algorithm controls three heating stages according to water temperature error and its rate of change.

Each heating element is rated at 2 kW in the current hardware configuration.

### Firmware versions

| Device | Firmware |
|---|---|
| Main Controller | `thermostat_ESP32_v4.7.ino` |
| Room Panel | `CYD_room_thermostat_BT_v1.7.ino` |

### MQTT integration

The controller publishes water temperature, target water temperature, room temperature, operating mode, heating stage count, uptime and network information.

It accepts room temperature, room setpoint and heating disable commands.

MQTT integration allows connection to MajorDoMo and other smart home platforms.

### Safety notice

This project controls high-power electrical heating equipment.

The firmware does not replace independent hardware safety devices.

Proper circuit breakers, residual-current protection, protective grounding, suitably rated contactors and an independent overtemperature protection device are mandatory.

Mains wiring must be designed and installed by a qualified electrician.

### Project status

The project is under real-world testing and active development.

Contributions, suggestions, bug reports and improvements are welcome.

---

**HeatLogic ESP — Open Source Smart Heating Controller**
:::
