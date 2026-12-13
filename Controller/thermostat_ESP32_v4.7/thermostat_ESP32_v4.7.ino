/*
  thermostat_ESP32_v4.7.ino
  Версия прошивки: 4.7

  ИЗМЕНЕНИЯ ВЕРСИИ 4.7:
  - Стабилизирован комнатный PID с учётом высокой тепловой инерции отопления.
  - Комнатная температура фильтруется экспоненциальным скользящим средним
    с постоянной времени 30 секунд; производная рассчитывается по фильтру.
  - Добавлена зона нечувствительности комнатной ошибки ±0.10 C.
  - Скорость изменения целевой температуры воды ограничена 1 C за 15 секунд,
    чтобы PID не менял требование к котлу рывками.
  - Коэффициенты PID, адаптивное управление ТЭНами, защиты, MQTT, Bluetooth,
    OTA, веб-интерфейс и интерфейс CYD сохранены без изменений.

  ИЗМЕНЕНИЯ ВЕРСИИ 4.6:
  - Добавлены ручной и автоматический режимы регулирования. Кнопка энкодера
    переключает режимы; вращение энкодера в ручном режиме меняет уставку воды.
  - В автоматическом режиме комнатный PID рассчитывает целевую температуру
    теплоносителя, а адаптивный алгоритм v4.5 по-прежнему выбирает 1/2/3 ТЭНа.
  - Изменение комнатной уставки от CYD или MQTT автоматически включает AUTO.
    Повторная публикация прежней уставки не переключает режим.
  - Добавлен приём комнатной температуры по MQTT; приоритет у свежих данных CYD,
    затем у свежих MQTT-данных. При потере обоих источников возврат в MANUAL.
  - Добавлена MQTT-телеметрия режима, комнатных значений и эффективной уставки воды.
  - Интерфейс и прошивка CYD не изменяются.

  ИЗМЕНЕНИЯ ВЕРСИИ 4.5:
  - Фиксированное управление ступенями по двум порогам гистерезиса заменено
    адаптивным ступенчатым управлением мощностью 2/4/6 кВт.
  - Контроллер оценивает тренд температуры теплоносителя по окну последних
    20 секунд, чтобы не реагировать на одиночные колебания DS18B20.
  - Если температура отстаёт от уставки и нагрев недостаточен, подключается
    следующая ступень; при отрицательном тренде эскалация ускоряется.
  - Добавлены интервалы между переключениями ступеней и постепенное снижение
    мощности при восстановлении нормального роста температуры.
  - При достижении уставки нагрев выключается; все прежние аварийные отключения
    и запрет нагрева имеют безусловный приоритет.
  - Комнатный PID в v4.5 ещё не был добавлен; он реализован в v4.6.

  ИЗМЕНЕНИЯ ВЕРСИИ 4.4:
  - Добавлена комнатная уставка, хранящаяся в NVS основного контроллера.
  - CYD передаёт новую уставку командой SET_ROOM_TARGET=<значение>.
  - Контроллер проверяет диапазон 5.0...35.0 C, сохраняет изменившееся
    значение и подтверждает его JSON-ответом ACK.
  - Комнатная уставка включена в периодическую Bluetooth-телеметрию,
    поэтому CYD получает сохранённое значение при подключении и после
    перезапуска контроллера.
  - Последнее измерение комнатной температуры остаётся только в RAM:
    измерения не записываются в NVS каждую секунду, чтобы не изнашивать
    энергонезависимую память; после перезапуска требуется новое измерение.
  - PID и алгоритм управления ТЭНами пока НЕ включены и не изменены.

  ИЗМЕНЕНИЯ ВЕРСИИ 4.3:
  - Добавлен контроль свежести комнатной температуры, поступающей от CYD.
  - Если корректное значение не поступает 60 секунд, в Serial Monitor
    один раз выводится предупреждение о потере/устаревании данных.
  - При возобновлении корректных данных выводится сообщение о восстановлении.
  - Контроль свежести только диагностический: PID, уставка воды, реле и
    алгоритм управления нагревом не изменены.

  ИЗМЕНЕНИЯ ВЕРСИИ 4.2:
  - Добавлен приём команды ROOM_TEMP=<температура> от пульта CYD по Bluetooth SPP.
  - Полученное значение проверяется на корректность числа и диапазон -40...85 °C.
  - Принятая комнатная температура сохраняется только в оперативной памяти
    и выводится в Serial Monitor; PID, уставка воды и управление реле не меняются.
  - Существующие команды SET_TARGET, SET_DISABLE и GET_STATUS сохранены.
  - Существующие Wi-Fi, MQTT, OTA, защиты и логика управления ТЭНами не изменены.
  Контроллер трехступенчатого электрического котла для ESP32-WROOM-32.

  ВАЖНО ПО БЕЗОПАСНОСТИ:
  - Реле активны уровнем HIGH. При старте все выходы переводятся в LOW.
  - При ошибке DS18B20 нагрев немедленно отключается.
  - При достижении MAX_WATER_TEMP_C срабатывает защелкиваемая программная
    авария перегрева. Сброс этой защелки — только перезапуском контроллера.
  - Программная защита НЕ заменяет независимый аппаратный термостат,
    аварийный ограничитель температуры и правильно рассчитанную силовую часть.
  - Перед подключением ТЭНов проверьте логику на светодиодах/низковольтной
    нагрузке. Не загружайте скетч сразу на работающий котел.

  Распиновка ESP32-WROOM-32:
    DS18B20 DATA   GPIO 4  (подтяжка 4.7 кОм к 3.3 В)
    Реле ступени 1 GPIO 25
    Реле ступени 2 GPIO 26
    Реле ступени 3 GPIO 27
    Энкодер S1    GPIO 32 (фаза A, активный уровень LOW)
    Энкодер S2    GPIO 33 (фаза B, активный уровень LOW)
    Энкодер KEY   GPIO 13 (кнопка, активный уровень LOW)
    Кнопка Wi-Fi  GPIO 16 (к GND при старте для режима настройки)
    OLED SDA      GPIO 21
    OLED SCL      GPIO 22

  Библиотеки Arduino IDE:
    - U8g2
    - PubSubClient
    - ArduinoOTA (входит в пакет ESP32 Arduino Core)
    - BluetoothSerial (входит в пакет ESP32 Arduino Core для ESP32-WROOM-32)
    - OneWire
    - DallasTemperature
  Preferences, WiFi, WebServer и Wire входят в пакет ESP32 Arduino Core.

  MQTT-топики приведены к согласованной схеме boiler/:
    Комнатная температура:
      boiler/room/temperature/current       — подписка, вход от умного дома
      boiler/room/temperature/controller_current — публикация выбранного значения
    Комнатная уставка:
      boiler/room/temperature/set           — подписка, входящая уставка
      boiler/room/temperature/saved         — публикация сохранённой уставки
    Температура теплоносителя:
      boiler/water/temperature/current      — публикация
      boiler/water/temperature/set          — публикация
    Состояние нагрева:
      boiler/heating/power                  — публикация
      boiler/heating/disable                — подписка/публикация
    Состояние контроллера:
      boiler/status, boiler/uptime, boiler/network/ip — публикация

  В версиях 4.4–4.5 хранение комнатной уставки было реализовано для CYD.
  В v4.6 PID включён в режиме AUTO; режим MANUAL использует отдельную
  сохранённую уставку теплоносителя. Входящая команда старого normal_temp
  отключена и не используется.

  Bluetooth: сервер Classic SPP, имя Boiler_Thermostat, PIN 2468.
  Команды от пульта (строка с LF): ROOM_TEMP=21.5,
  SET_ROOM_TARGET=22.5, SET_TARGET=55, SET_DISABLE=1/0, GET_STATUS.
  Комнатная уставка хранится в NVS и передаётся пульту в JSON-телеметрии.
  Комнатная температура используется PID в автоматическом режиме; в ручном
  режиме регулятор работает по отдельной сохранённой уставке воды.
  Телеметрия котла отправляется JSON-строкой каждую секунду при подключённом пульте.
  OTA: прошивка по Wi-Fi через Arduino IDE, имя boiler-esp32.local, порт 3232.
  Перед использованием обязательно замените OTA_PASSWORD на собственный пароль.

  Примечание: имена MQTT-топиков приведены к согласованной схеме boiler/.
*/

#include <WiFi.h>
#include <WebServer.h>
#include <Preferences.h>
#include <PubSubClient.h>
#include <WiFiClient.h>
#include <ArduinoOTA.h>
#include <BluetoothSerial.h>
#include <esp_bt_device.h>
#include <OneWire.h>
#include <DallasTemperature.h>
#include <Wire.h>
#include <U8g2lib.h>
#include <math.h>
#include <stdlib.h>

// ============================================================================
// ОТЛАДКА SERIAL MONITOR
// ============================================================================
// Откройте Serial Monitor в Arduino IDE и выберите скорость 115200 бод.
// DEBUG_ENABLED можно установить в 0, чтобы отключить подробные сообщения.
#define FIRMWARE_VERSION "4.7"
#define DEBUG_ENABLED 1
// Если направление изменения уставки окажется обратным, установите 1.
// По полученной последовательности S2 LOW -> S1 LOW -> S2 HIGH -> S1 HIGH
// текущая таблица декодирования трактует это направление как уменьшение уставки.
#define ENCODER_REVERSE_DIRECTION 0
// 1 — печатать каждое изменение фаз S1/S2; 0 — только завершённый шаг энкодера.
#define DEBUG_ENCODER_EDGES 1

#if DEBUG_ENABLED
  // Макрос печатает время с момента запуска и сообщение с переводом строки.
  #define LOG_INFO(message) do { Serial.printf("[%10lu ms] [INFO] ", (unsigned long)millis()); Serial.println(message); } while (0)
  // Макрос для ошибок; такие сообщения требуют внимания.
  #define LOG_ERROR(message) do { Serial.printf("[%10lu ms] [ERROR] ", (unsigned long)millis()); Serial.println(message); } while (0)
  // Макрос для подробных значений и диагностики.
  #define LOG_DEBUG(message) do { Serial.printf("[%10lu ms] [DEBUG] ", (unsigned long)millis()); Serial.println(message); } while (0)
#else
  #define LOG_INFO(message) do {} while (0)
  #define LOG_ERROR(message) do {} while (0)
  #define LOG_DEBUG(message) do {} while (0)
#endif

// ============================================================================
// 1. НАСТРОЙКИ, КОТОРЫЕ МОЖНО ИЗМЕНИТЬ
// ============================================================================

// Выберите ровно один дисплей.
// Для текущего тестового OLED SSD1306 64x48 оставьте 1.
// Когда подключите SH1106 128x64: закомментируйте первую строку
// и раскомментируйте вторую.
#define DISPLAY_SSD1306_64X48
// #define DISPLAY_SH1106_128X64

// Пины ESP32-WROOM-32
static const uint8_t PIN_ONEWIRE = 4;
static const uint8_t PIN_RELAY_1 = 25;
static const uint8_t PIN_RELAY_2 = 26;
static const uint8_t PIN_RELAY_3 = 27;
static const uint8_t PIN_ENC_S1  = 32; // Фаза S1 квадратурного энкодера.
static const uint8_t PIN_ENC_S2  = 33; // Фаза S2 квадратурного энкодера.
static const uint8_t PIN_ENC_KEY = 13; // Кнопка энкодера KEY.
static const uint8_t PIN_SETUP   = 16;
static const uint8_t PIN_OLED_SDA = 21;
static const uint8_t PIN_OLED_SCL = 22;

// Реле включаются HIGH, выключаются LOW.
static const uint8_t RELAY_ON  = HIGH;
static const uint8_t RELAY_OFF = LOW;

// Температурные ограничения.
// Это стартовые значения, их необходимо сверить с паспортом котла,
// гидравлической схемой и допустимой температурой теплоносителя.
static const int MIN_SETPOINT_C = 0;
static const int MAX_SETPOINT_C = 90;
static const float MAX_WATER_TEMP_C = 95.0f; // аварийный порог, защелкивается

// Параметры адаптивного управления мощностью (v4.5).
// Все ТЭНы одинаковые: каждая ступень добавляет 2 кВт.
// Тренд вычисляется по изменению температуры за последние 20 секунд.
static const uint8_t TREND_SAMPLE_COUNT = 21;       // 21 измерение примерно за 20 секунд.
static const float HEATING_DEMAND_STAGE_2_C = 5.0f; // При таком отставании базово требуется 4 кВт.
static const float HEATING_DEMAND_STAGE_3_C = 10.0f;// При таком отставании базово требуется 6 кВт.
static const float TREND_LOW_C_PER_MIN = 0.10f;     // Ниже — нагрев слишком медленный.
static const float TREND_STOP_C_PER_MIN = 0.03f;    // Практически остановившийся нагрев.
static const float TREND_FALLING_C_PER_MIN = -0.05f;// Температура заметно снижается.
static const float TREND_GOOD_C_PER_MIN = 0.25f;    // Устойчивый достаточный рост для снижения мощности.
static const float MIN_ERROR_FOR_TREND_BOOST_C = 2.0f;
static const uint32_t ADAPTIVE_STAGE_SWITCH_MS = 15000; // Минимальная пауза между ступенчатыми переключениями.
static const uint32_t ADAPTIVE_FAST_SWITCH_MS = 10000;  // При падающей температуре — ускоренная эскалация.

// Периоды задач, миллисекунды.
static const uint32_t SENSOR_CONVERSION_MS = 800;  // DS18B20 при 12 битах — до 750 мс
static const uint32_t SENSOR_REQUEST_MS = 1000;
static const uint32_t CONTROL_PERIOD_MS = 1000;
static const uint32_t DISPLAY_PERIOD_MS = 1000;
static const uint32_t MQTT_PUBLISH_PERIOD_MS = 10000;
static const uint32_t MQTT_RETRY_PERIOD_MS = 5000;
static const uint32_t WIFI_RETRY_PERIOD_MS = 15000;

// Параметры точки доступа настройки.
const char *CONFIG_AP_SSID = "WiFi Config";
// Пароль AP не задан: точка доступа открытая. Для эксплуатации можно
// задать пароль длиной не менее 8 символов и передать его в softAP().

// MQTT — в исходном проекте авторизация не использовалась.
// Если брокер требует логин/пароль, потребуется добавить их в форму и connect().
static const uint16_t DEFAULT_MQTT_PORT = 1883;

// Параметры OTA-обновления через Wi-Fi.
// ВАЖНО: замените пароль на собственный до эксплуатации контроллера.
// Пароль используется ArduinoOTA и запрашивается Arduino IDE при загрузке.
const char *OTA_HOSTNAME = "boiler-esp32";          // Имя устройства в локальной сети/mDNS.
const char *OTA_PASSWORD = "CHANGE_ME_OTA_PASSWORD"; // ОБЯЗАТЕЛЬНО замените на свой пароль.
static const uint16_t OTA_PORT = 3232;               // Стандартный порт ArduinoOTA.

// Параметры Bluetooth Classic SPP. Поддерживается ESP32-WROOM-32.
const char *BT_DEVICE_NAME = "Boiler_Thermostat"; // Имя, которое увидит пульт при поиске Bluetooth.
const char *BT_PAIR_PIN = "2468";                 // PIN сопряжения; можно заменить своим четырёхзначным PIN.
static const uint32_t BT_STATUS_PERIOD_MS = 1000;  // Период передачи телеметрии подключённому пульту.
static const uint32_t ROOM_TEMP_TIMEOUT_MS = 60000; // Через 60 секунд без корректного ROOM_TEMP данные считаются устаревшими.

// Комнатная уставка, которую задаёт пользователь на CYD.
// Значение хранится с точностью 0.1 C; текущие кнопки пульта меняют его шагом 0.5 C.
static const float ROOM_TARGET_MIN_C = 5.0f;
static const float ROOM_TARGET_MAX_C = 35.0f;
static const float DEFAULT_ROOM_TARGET_C = 22.0f;

// Начальные коэффициенты комнатного PID. Это стартовая настройка для наладки
// на реальной системе, а не окончательно подобранные значения.
// Выход регулятора — требуемая температура теплоносителя в градусах C.
static const float PID_BASE_WATER_C = 30.0f;
static const float PID_KP = 8.0f;       // C воды на 1 C ошибки комнаты.
static const float PID_KI = 0.25f;      // C воды на (C ошибки * минуту).
static const float PID_KD = 0.15f;       // C воды на (C/мин скорости комнаты).
static const float PID_MIN_WATER_C = 20.0f;
static const float PID_MAX_WATER_C = 75.0f;
static const float PID_INTEGRAL_LIMIT = 120.0f;
// Фильтр комнатного датчика: краткие колебания подавляются, устойчивые
// изменения температуры проходят постепенно. Это подходит инерционной системе.
static const float PID_ROOM_FILTER_TAU_SEC = 30.0f;
// В пределах этой ошибки комнатная температура считается достигнутой.
static const float PID_ROOM_DEADBAND_C = 0.10f;
// Ограничение скорости изменения уставки воды: не более 1 C за 15 секунд.
static const float PID_WATER_TARGET_SLEW_C_PER_SEC = 1.0f / 15.0f;
static const uint32_t ROOM_SOURCE_TIMEOUT_MS = 60000;


// Согласованные MQTT-топики. Имена заданы сразу для всей будущей схемы.
// Используются входящие топики комнатной температуры/уставки и публикация
// выбранной температуры, сохранённой уставки, режима и состояния котла.
const char *TOPIC_ROOM_CURRENT_TEMP = "boiler/room/temperature/current";
const char *TOPIC_ROOM_SET_TEMP     = "boiler/room/temperature/set";
const char *TOPIC_ROOM_SAVED_TEMP   = "boiler/room/temperature/saved";
const char *TOPIC_CONTROL_MODE      = "boiler/control/mode";
const char *TOPIC_ROOM_USED_TEMP    = "boiler/room/temperature/controller_current";
const char *TOPIC_WATER_CURRENT_TEMP = "boiler/water/temperature/current";
const char *TOPIC_WATER_SET_TEMP     = "boiler/water/temperature/set";
const char *TOPIC_HEATING_DISABLE   = "boiler/heating/disable";
const char *TOPIC_HEATING_POWER     = "boiler/heating/power";
const char *TOPIC_STATUS             = "boiler/status";
const char *TOPIC_UPTIME             = "boiler/uptime";
const char *TOPIC_IPADDR             = "boiler/network/ip";

// ============================================================================
// 2. ОБЪЕКТЫ БИБЛИОТЕК
// ============================================================================

#if defined(DISPLAY_SSD1306_64X48)
U8G2_SSD1306_64X48_ER_F_HW_I2C oled(U8G2_R0, U8X8_PIN_NONE);
#elif defined(DISPLAY_SH1106_128X64)
U8G2_SH1106_128X64_NONAME_F_HW_I2C oled(U8G2_R0, U8X8_PIN_NONE);
#else
#error "Выберите тип OLED: DISPLAY_SSD1306_64X48 или DISPLAY_SH1106_128X64"
#endif

Preferences preferences;
WebServer web(80);
WiFiClient wifiClient;
PubSubClient mqtt(wifiClient);
BluetoothSerial SerialBT; // Bluetooth Classic SPP: основной ESP32 работает сервером.
OneWire oneWire(PIN_ONEWIRE);
DallasTemperature temperatureSensor(&oneWire);

// Предварительные объявления функций, которые вызываются до своих определений.
void setAutomaticMode(bool enabled, const char *reason);
void updateRoomTemperatureSource();
void updateRoomPID();

// ============================================================================
// 3. СОСТОЯНИЕ КОНТРОЛЛЕРА
// ============================================================================

String wifiSsid;
String wifiPassword;
String mqttHost;
uint16_t mqttPort = DEFAULT_MQTT_PORT;

int targetT = 50;             // Эффективная уставка воды, используемая адаптивным регулятором.
int manualWaterTargetT = 50;  // Отдельно сохранённая ручная уставка теплоносителя.
bool automaticMode = false;  // После запуска безопасно начинаем в ручном режиме.
float pidIntegral = 0.0f;
float pidPreviousRoomTemp = NAN; // Предыдущее ОТФИЛЬТРОВАННОЕ значение для D-составляющей.
float pidFilteredRoomTemp = NAN;
bool pidFilterInitialized = false;
float pidSlewedWaterTarget = NAN; // Плавно изменяемая внутренняя уставка воды.
uint32_t pidLastAt = 0;
uint32_t autoModeStartedAt = 0;
bool roomSourceSeenInAuto = false;
float mqttRoomTemperature = NAN;
bool mqttRoomTemperatureValid = false;
uint32_t mqttRoomTemperatureAt = 0;
float controlRoomTemperature = NAN;
bool controlRoomTemperatureValid = false;
String controlRoomSource = "none";
float tempC = NAN;            // последняя измеренная температура
bool sensorOk = false;        // достоверность показаний датчика
bool heatingDisabled = false; // команда отключения нагрева по MQTT/вебу
bool overheatLatched = false; // защелка аварии перегрева

bool relay1State = false;
bool relay2State = false;
bool relay3State = false;
uint8_t powerStages = 0;

// История температуры для расчёта скорости нагрева/охлаждения.
// Массив хранит только последние 21 корректное измерение DS18B20.
float trendTemperatures[TREND_SAMPLE_COUNT] = {0};
uint32_t trendTimestamps[TREND_SAMPLE_COUNT] = {0};
uint8_t trendSampleCount = 0;
uint8_t trendWriteIndex = 0;
float waterTrendCPerMin = NAN;       // Положительное значение — вода нагревается.
bool waterTrendValid = false;       // Становится true после заполнения окна наблюдения.
uint32_t lastAdaptiveSwitchAt = 0;  // Время последнего фактического переключения реле.

// Последние состояния реле нужны, чтобы печатать лог только при переключении.
bool relayLogInitialized = false;

bool accessPointMode = false;
bool webStarted = false;
bool wifiConnectionStarted = false;
bool otaStarted = false;             // OTA-сервис запущен после получения IP по Wi-Fi.
bool bluetoothStarted = false;        // Флаг успешного запуска Bluetooth SPP.
bool bluetoothClientConnected = false; // Последнее известное состояние подключения пульта.
uint32_t lastBluetoothStatusAt = 0;    // Время последней отправки телеметрии пульту.
char bluetoothRxLine[96];             // Буфер одной входящей команды от пульта.
uint8_t bluetoothRxLength = 0;         // Число принятых символов команды.

// Последняя комнатная температура, полученная от CYD.
// На этом этапе значение только диагностическое и не участвует в регулировании.
float remoteRoomTemperature = NAN;
bool remoteRoomTemperatureValid = false;
uint32_t remoteRoomTemperatureAt = 0;
uint32_t bootAtForRoomTemperature = 0; // Отсчёт времени ожидания первого значения CYD.
bool remoteRoomTemperatureEverReceived = false; // Было ли хотя бы одно корректное значение от CYD.
bool remoteRoomTemperatureStale = false;        // Уже выведено предупреждение об устаревших данных.

// Комнатная уставка — постоянная настройка, авторитетное значение хранится в NVS котла.
float roomTargetTemperature = DEFAULT_ROOM_TARGET_C;

uint32_t sensorRequestAt = 0;
uint32_t lastSensorRequestAt = 0;
uint32_t lastGoodSensorAt = 0;
uint32_t lastControlAt = 0;
uint32_t lastDisplayAt = 0;
uint32_t lastMqttPublishAt = 0;
uint32_t lastMqttAttemptAt = 0;
uint32_t lastWifiAttemptAt = 0;

bool sensorConversionPending = false;

// Энкодер: опрос без прерываний. Это надёжнее, чем прерывание на каждом фронте
// для такой медленной задачи, как изменение температурной уставки.
uint8_t encoderPreviousState = 0;          // Предыдущее двухбитное состояние S1/S2.
int8_t encoderQuarterSteps = 0;             // Накопленные четверть-шаги квадратуры.
bool encoderButtonPrevious = HIGH;         // Последнее принятое состояние KEY.
uint32_t encoderButtonChangedAt = 0;        // Время последнего принятого изменения KEY.
static const uint32_t ENCODER_DEBOUNCE_MS = 35; // Фильтр дребезга кнопки, миллисекунды.

// Таблица переходов квадратурного энкодера.
const int8_t ENCODER_TRANSITIONS[16] = {
   0, -1,  1,  0,
   1,  0,  0, -1,
  -1,  0,  0,  1,
   0,  1, -1,  0
};

// ============================================================================
// 4. ВСПОМОГАТЕЛЬНЫЕ ФУНКЦИИ
// ============================================================================

// Сохраняет только уставку температуры в энергонезависимую память ESP32.
void saveTargetTemperature() {
  LOG_DEBUG("saveTargetTemperature(): запись уставки в NVS");
  preferences.begin("boiler", false);                 // Открываем раздел NVS для записи.
  preferences.putInt("target", manualWaterTargetT);   // Сохраняем именно ручную уставку воды.
  preferences.end();                                   // Закрываем раздел и завершаем запись.
  Serial.printf("[NVS] Ручная уставка сохранена: %d C\n", manualWaterTargetT);
}

// Сохраняет комнатную уставку в NVS только при фактическом изменении.
// В NVS хранится целое число десятых долей градуса: 22.5 C -> 225.
void saveRoomTargetTemperature() {
  const int16_t storedValue = (int16_t)lroundf(roomTargetTemperature * 10.0f);
  preferences.begin("boiler", false);
  preferences.putShort("room_tgt10", storedValue);
  preferences.end();
  Serial.printf("[NVS] Комнатная уставка сохранена: %.1f C\n",
                roomTargetTemperature);
}

// Принимает новую комнатную уставку, проверяет диапазон и сохраняет
// её только тогда, когда значение действительно изменилось.
bool setRoomTargetTemperature(float value, bool save) {
  if (!isfinite(value) ||
      value < ROOM_TARGET_MIN_C ||
      value > ROOM_TARGET_MAX_C) {
    return false;
  }

  // Убираем погрешность двоичного float и фиксируем точность 0.1 C.
  const float normalized = lroundf(value * 10.0f) / 10.0f;
  if (fabsf(normalized - roomTargetTemperature) < 0.05f) {
    return true; // Повторная команда с тем же значением не вызывает запись NVS.
  }

  const float oldValue = roomTargetTemperature;
  roomTargetTemperature = normalized;
  Serial.printf("[ROOM SETPOINT] %.1f -> %.1f C\n",
                oldValue, roomTargetTemperature);

  // Только реальное изменение уставки от внешнего источника включает AUTO.
  // При новой уставке очищаем накопленную интегральную составляющую PID.
  pidIntegral = 0.0f;
  pidPreviousRoomTemp = NAN;
  pidFilteredRoomTemp = NAN;
  pidFilterInitialized = false;
  pidSlewedWaterTarget = NAN;
  pidLastAt = millis();
  setAutomaticMode(true, "изменена комнатная уставка");
  if (save) saveRoomTargetTemperature();
  if (mqtt.connected()) {
    char roomBuffer[16];
    snprintf(roomBuffer, sizeof(roomBuffer), "%.1f", roomTargetTemperature);
    mqtt.publish(TOPIC_ROOM_SAVED_TEMP, roomBuffer, true);
  }
  return true;
}

// Сохраняет все настройки Wi-Fi, MQTT и уставку.
void saveConfiguration() {
  LOG_INFO("saveConfiguration(): сохранение настроек");
  preferences.begin("boiler", false);                 // Открываем раздел NVS для записи.
  preferences.putString("ssid", wifiSsid);             // Сохраняем имя Wi-Fi сети.
  preferences.putString("pass", wifiPassword);         // Сохраняем пароль Wi-Fi.
  preferences.putString("mqtt", mqttHost);             // Сохраняем адрес MQTT-брокера.
  preferences.putUShort("port", mqttPort);             // Сохраняем порт MQTT.
  preferences.putInt("target", manualWaterTargetT);   // Сохраняем ручную уставку, а не временный PID-выход.
  preferences.end();                                   // Закрываем раздел NVS.
  LOG_INFO("saveConfiguration(): настройки сохранены");
}

// Загружает сохранённые настройки при старте контроллера.
void loadConfiguration() {
  LOG_INFO("loadConfiguration(): чтение настроек NVS");
  preferences.begin("boiler", true);                   // Открываем раздел NVS только для чтения.
  wifiSsid = preferences.getString("ssid", "");        // Читаем SSID или пустую строку.
  wifiPassword = preferences.getString("pass", "");    // Читаем пароль или пустую строку.
  mqttHost = preferences.getString("mqtt", "");        // Читаем адрес брокера или пустую строку.
  mqttPort = preferences.getUShort("port", DEFAULT_MQTT_PORT); // Читаем порт или стандартный.
  manualWaterTargetT = preferences.getInt("target", 50); // Читаем ручную уставку воды.
  const int16_t storedRoomTarget = preferences.getShort(
      "room_tgt10", (int16_t)lroundf(DEFAULT_ROOM_TARGET_C * 10.0f));
  preferences.end();                                    // Закрываем раздел NVS.

  manualWaterTargetT = constrain(manualWaterTargetT, MIN_SETPOINT_C, MAX_SETPOINT_C);
  targetT = manualWaterTargetT; // После перезапуска всегда стартуем в ручном режиме.
  roomTargetTemperature = storedRoomTarget / 10.0f;     // Восстанавливаем комнатную уставку с точностью 0.1 C.
  if (!isfinite(roomTargetTemperature) ||
      roomTargetTemperature < ROOM_TARGET_MIN_C ||
      roomTargetTemperature > ROOM_TARGET_MAX_C) {
    roomTargetTemperature = DEFAULT_ROOM_TARGET_C;       // Защита от некорректного/старого значения NVS.
  }
  if (mqttPort == 0) mqttPort = DEFAULT_MQTT_PORT;       // Защита от некорректного нулевого порта.
  Serial.printf("[NVS] SSID='%s', MQTT='%s:%u', water_target=%d C, room_target=%.1f C\n",
                wifiSsid.c_str(), mqttHost.c_str(), mqttPort,
                manualWaterTargetT, roomTargetTemperature);
  LOG_INFO("loadConfiguration(): настройки загружены");
}

// Устанавливает три физических выхода реле и регистрирует только реальные изменения.
void setRelayOutputs(bool r1, bool r2, bool r3) {
  // Запоминаем прежние состояния до изменения выходов.
  bool old1 = relay1State;
  bool old2 = relay2State;
  bool old3 = relay3State;

  // Записываем физические уровни на GPIO: HIGH включает реле, LOW выключает.
  digitalWrite(PIN_RELAY_1, r1 ? RELAY_ON : RELAY_OFF);
  digitalWrite(PIN_RELAY_2, r2 ? RELAY_ON : RELAY_OFF);
  digitalWrite(PIN_RELAY_3, r3 ? RELAY_ON : RELAY_OFF);

  // Синхронизируем программные состояния с выходами.
  relay1State = r1;
  relay2State = r2;
  relay3State = r3;
  powerStages = (uint8_t)r1 + (uint8_t)r2 + (uint8_t)r3;

  // Запоминаем время реального переключения: адаптивный алгоритм не будет
  // часто щёлкать реле при шуме датчика или колебаниях тренда.
  if (old1 != r1 || old2 != r2 || old3 != r3) {
    lastAdaptiveSwitchAt = millis();
  }

  // Печатаем сообщение только при первом вызове или изменении хотя бы одного реле.
  if (!relayLogInitialized || old1 != r1 || old2 != r2 || old3 != r3) {
    Serial.printf("[%10lu ms] [RELAY] R1=%s, R2=%s, R3=%s; активных ступеней=%u\n",
                  (unsigned long)millis(), r1 ? "ON" : "OFF", r2 ? "ON" : "OFF",
                  r3 ? "ON" : "OFF", powerStages);
    relayLogInitialized = true;
  }
}

// Немедленно отключает все ступени нагрева.
void allRelaysOff() {
  LOG_DEBUG("allRelaysOff(): команда выключить все реле");
  setRelayOutputs(false, false, false);
}

void setTargetTemperature(int value, bool save) {
  int oldTarget = manualWaterTargetT;
  manualWaterTargetT = constrain(value, MIN_SETPOINT_C, MAX_SETPOINT_C);
  if (!automaticMode) targetT = manualWaterTargetT;
  if (manualWaterTargetT != oldTarget) {
    Serial.printf("[MANUAL WATER SETPOINT] %d -> %d C\n", oldTarget, manualWaterTargetT);
  }
  if (save) saveTargetTemperature();
}

// Переключение режима. В ручном режиме PID не меняет заданную температуру воды.
void setAutomaticMode(bool enabled, const char *reason) {
  if (automaticMode == enabled) return;
  automaticMode = enabled;
  pidIntegral = 0.0f;
  pidPreviousRoomTemp = NAN;
  pidFilteredRoomTemp = NAN;
  pidFilterInitialized = false;
  pidSlewedWaterTarget = NAN;
  pidLastAt = millis();
  autoModeStartedAt = pidLastAt;
  roomSourceSeenInAuto = false;
  if (!automaticMode) {
    targetT = manualWaterTargetT;
    Serial.printf("[MODE] MANUAL; ручная уставка воды=%d C; причина: %s\n",
                  manualWaterTargetT, reason);
  } else {
    Serial.printf("[MODE] AUTO; комнатная уставка=%.1f C; причина: %s\n",
                  roomTargetTemperature, reason);
  }
}

// Выбирает наиболее свежий доступный источник комнатной температуры.
void updateRoomTemperatureSource() {
  const uint32_t now = millis();
  bool cydFresh = remoteRoomTemperatureValid &&
      (uint32_t)(now - remoteRoomTemperatureAt) <= ROOM_SOURCE_TIMEOUT_MS;
  bool mqttFresh = mqttRoomTemperatureValid &&
      (uint32_t)(now - mqttRoomTemperatureAt) <= ROOM_SOURCE_TIMEOUT_MS;

  if (cydFresh) {
    controlRoomTemperature = remoteRoomTemperature;
    controlRoomTemperatureValid = true;
    controlRoomSource = "CYD";
  } else if (mqttFresh) {
    controlRoomTemperature = mqttRoomTemperature;
    controlRoomTemperatureValid = true;
    controlRoomSource = "MQTT";
  } else {
    controlRoomTemperatureValid = false;
    controlRoomTemperature = NAN;
    controlRoomSource = "none";
  }
}

// Комнатный PID. Его выход — целевая температура теплоносителя.
// Сначала сглаживаем комнатный датчик, затем рассчитываем PID и ограничиваем
// скорость изменения уставки воды. Адаптивное управление ступенями ниже
// продолжает работать по targetT без изменения своей логики.
void updateRoomPID() {
  if (!automaticMode) return;
  updateRoomTemperatureSource();
  if (!controlRoomTemperatureValid) {
    // При первом включении AUTO даём датчикам до 60 секунд на передачу.
    // Если источник уже работал, но оба канала стали stale, сразу возвращаем MANUAL.
    if (!roomSourceSeenInAuto &&
        (uint32_t)(millis() - autoModeStartedAt) <= ROOM_SOURCE_TIMEOUT_MS) {
      return;
    }
    Serial.println("[PID] Нет свежей комнатной температуры: возврат в MANUAL");
    setAutomaticMode(false, "потеря комнатных датчиков более 60 секунд");
    return;
  }
  roomSourceSeenInAuto = true;

  const uint32_t now = millis();
  if (pidLastAt == 0) {
    pidLastAt = now;
    pidFilteredRoomTemp = controlRoomTemperature;
    pidPreviousRoomTemp = pidFilteredRoomTemp;
    pidFilterInitialized = true;
    pidSlewedWaterTarget = (float)targetT;
    return;
  }

  const uint32_t elapsedMs = (uint32_t)(now - pidLastAt);
  if (elapsedMs < 250) return;
  // Не даём длинной паузе после блокировки создать чрезмерный шаг фильтра.
  const float dtSeconds = constrain((float)elapsedMs / 1000.0f, 0.25f, 60.0f);
  const float dtMinutes = dtSeconds / 60.0f;

  // Экспоненциальный фильтр с постоянной времени 30 секунд.
  // При частых обновлениях CYD единичные скачки почти не влияют на PID.
  if (!pidFilterInitialized || !isfinite(pidFilteredRoomTemp)) {
    pidFilteredRoomTemp = controlRoomTemperature;
    pidPreviousRoomTemp = pidFilteredRoomTemp;
    pidFilterInitialized = true;
  } else {
    const float alpha = dtSeconds / (PID_ROOM_FILTER_TAU_SEC + dtSeconds);
    pidFilteredRoomTemp += alpha * (controlRoomTemperature - pidFilteredRoomTemp);
  }

  float error = roomTargetTemperature - pidFilteredRoomTemp;
  // Небольшие колебания вокруг комнатной уставки не должны раскачивать PID.
  if (fabsf(error) <= PID_ROOM_DEADBAND_C) error = 0.0f;

  float roomRate = 0.0f;
  if (isfinite(pidPreviousRoomTemp) && dtMinutes > 0.0f) {
    // Производная берётся от фильтрованной температуры, а не от сырых данных.
    roomRate = (pidFilteredRoomTemp - pidPreviousRoomTemp) / dtMinutes;
  }

  const float candidateIntegral = constrain(
      pidIntegral + error * dtMinutes, -PID_INTEGRAL_LIMIT, PID_INTEGRAL_LIMIT);
  float requestedOutput = PID_BASE_WATER_C + PID_KP * error +
                          PID_KI * candidateIntegral - PID_KD * roomRate;

  // Anti-windup: интегратор не накапливает ошибку, когда выход уже
  // ограничен и дальнейшее накопление только ухудшило бы восстановление.
  if (!((requestedOutput > PID_MAX_WATER_C && error > 0.0f) ||
        (requestedOutput < PID_MIN_WATER_C && error < 0.0f))) {
    pidIntegral = candidateIntegral;
  }
  requestedOutput = constrain(requestedOutput, PID_MIN_WATER_C, PID_MAX_WATER_C);

  // Плавное изменение задания котлу. Ограничение применяется к внутреннему
  // float-значению, поэтому дробные шаги накапливаются, а не теряются при округлении.
  if (!isfinite(pidSlewedWaterTarget)) pidSlewedWaterTarget = (float)targetT;
  const float maxStep = PID_WATER_TARGET_SLEW_C_PER_SEC * dtSeconds;
  const float difference = requestedOutput - pidSlewedWaterTarget;
  if (difference > maxStep) pidSlewedWaterTarget += maxStep;
  else if (difference < -maxStep) pidSlewedWaterTarget -= maxStep;
  else pidSlewedWaterTarget = requestedOutput;

  const int calculatedTarget = (int)lroundf(pidSlewedWaterTarget);
  if (calculatedTarget != targetT) {
    const int old = targetT;
    targetT = calculatedTarget;
    Serial.printf("[PID] source=%s room=%.2f C filtered=%.2f C target=%.1f C error=%+.2f C rate=%+.3f C/min requested_water=%.1f C water_target=%d -> %d C\n",
                  controlRoomSource.c_str(), controlRoomTemperature,
                  pidFilteredRoomTemp, roomTargetTemperature, error, roomRate,
                  requestedOutput, old, targetT);
  }

  pidPreviousRoomTemp = pidFilteredRoomTemp;
  pidLastAt = now;
}

bool parseIntegerPayload(byte *payload, unsigned int length, int &value) {
  if (length == 0 || length > 10) return false;

  char buffer[12];
  memcpy(buffer, payload, length);
  buffer[length] = '\0';

  char *endPtr = nullptr;
  long parsed = strtol(buffer, &endPtr, 10);
  if (endPtr == buffer || *endPtr != '\0') return false;

  value = (int)parsed;
  return true;
}

bool parseBooleanPayload(byte *payload, unsigned int length, bool &value) {
  if (length == 0 || length > 10) return false;

  String text;
  text.reserve(length);
  for (unsigned int i = 0; i < length; i++) {
    text += (char)payload[i];
  }
  text.trim();
  text.toLowerCase();

  if (text == "1" || text == "true" || text == "on") {
    value = true;
    return true;
  }
  if (text == "0" || text == "false" || text == "off") {
    value = false;
    return true;
  }
  return false;
}

String jsonTemperature() {
  if (!sensorOk || isnan(tempC)) return "null";
  return String(tempC, 1);
}

// ============================================================================
// 5. OLED
// ============================================================================

void drawDisplay() {
  oled.clearBuffer();
  oled.setFont(u8g2_font_5x8_tf);

#if defined(DISPLAY_SSD1306_64X48)
  // Компактный экран 64x48: короткие ASCII-подписи помещаются лучше кириллицы.
  oled.drawStr(0, 7, WiFi.isConnected() ? "WIFI OK" : (accessPointMode ? "AP CONFIG" : "WIFI --"));
  oled.drawHLine(0, 9, 64);

  oled.setCursor(0, 19);
  oled.print("T:");
  if (sensorOk) oled.print(tempC, 1);
  else oled.print("ERR");

  oled.setCursor(0, 29);
  oled.print(automaticMode ? "AUTO:" : "MAN:");
  oled.print(targetT);

  oled.setCursor(0, 39);
  oled.print("HEAT:");
  oled.print(relay1State ? "1" : "-");
  oled.print(relay2State ? "2" : "-");
  oled.print(relay3State ? "3" : "-");

  if (overheatLatched) oled.drawStr(0, 47, "OVERHEAT!");
  else if (heatingDisabled) oled.drawStr(0, 47, "DISABLED");
  else if (!sensorOk) oled.drawStr(0, 47, "SENSOR ERR");
#else
  // Экран 128x64: более подробная информация.
  oled.drawStr(0, 8, WiFi.isConnected() ? "WiFi connected" : (accessPointMode ? "WiFi Config AP" : "WiFi disconnected"));
  oled.drawHLine(0, 10, 128);

  oled.setCursor(0, 23);
  oled.print("Current: ");
  if (sensorOk) {
    oled.print(tempC, 1);
    oled.print(" C");
  } else {
    oled.print("SENSOR ERROR");
  }

  oled.setCursor(0, 35);
  oled.print(automaticMode ? "AUTO: " : "Manual: ");
  oled.print(targetT);
  oled.print(" C");

  oled.setCursor(0, 47);
  oled.print("Stages: ");
  oled.print(relay1State ? "[1]" : "[ ]");
  oled.print(relay2State ? "[2]" : "[ ]");
  oled.print(relay3State ? "[3]" : "[ ]");

  oled.setCursor(0, 59);
  if (overheatLatched) oled.print("OVERHEAT LATCHED");
  else if (heatingDisabled) oled.print("HEATING DISABLED");
  else if (!sensorOk) oled.print("SENSOR FAULT");
  else oled.print(WiFi.isConnected() ? WiFi.localIP().toString() : "No network");
#endif

  oled.sendBuffer();
}

// ============================================================================
// 6. УПРАВЛЕНИЕ ТРЕМЯ СТУПЕНЯМИ НАГРЕВА
// ============================================================================

// Сбрасывает историю тренда. Вызывается после ошибки датчика, чтобы старые
// измерения не влияли на решение после восстановления связи.
void resetWaterTrend() {
  trendSampleCount = 0;
  trendWriteIndex = 0;
  waterTrendCPerMin = NAN;
  waterTrendValid = false;
}

// Добавляет корректное измерение в кольцевой буфер и вычисляет среднюю
// скорость изменения температуры за окно примерно 20 секунд.
void recordWaterTemperatureTrend(float temperature, uint32_t timestamp) {
  trendTemperatures[trendWriteIndex] = temperature;
  trendTimestamps[trendWriteIndex] = timestamp;
  trendWriteIndex = (uint8_t)((trendWriteIndex + 1) % TREND_SAMPLE_COUNT);

  if (trendSampleCount < TREND_SAMPLE_COUNT) trendSampleCount++;
  if (trendSampleCount < TREND_SAMPLE_COUNT) {
    waterTrendValid = false;
    waterTrendCPerMin = NAN;
    return;
  }

  // После заполнения буфера trendWriteIndex указывает на самое старое измерение.
  uint8_t oldestIndex = trendWriteIndex;
  uint8_t newestIndex = (uint8_t)((trendWriteIndex + TREND_SAMPLE_COUNT - 1) % TREND_SAMPLE_COUNT);
  uint32_t elapsedMs = (uint32_t)(trendTimestamps[newestIndex] - trendTimestamps[oldestIndex]);

  // Защита от некорректного/слишком короткого интервала.
  if (elapsedMs < 15000) {
    waterTrendValid = false;
    waterTrendCPerMin = NAN;
    return;
  }

  float elapsedMinutes = (float)elapsedMs / 60000.0f;
  waterTrendCPerMin = (trendTemperatures[newestIndex] - trendTemperatures[oldestIndex]) / elapsedMinutes;
  waterTrendValid = isfinite(waterTrendCPerMin);
}

void controlHeating() {
  LOG_DEBUG("controlHeating(): адаптивная оценка требуемой мощности");

  // Любая авария, запрет нагрева или потеря датчика имеют высший приоритет.
  if (!sensorOk || heatingDisabled || overheatLatched) {
    allRelaysOff();
    return;
  }

  // Дополнительная проверка аварийного предела непосредственно перед управлением.
  if (tempC >= MAX_WATER_TEMP_C) {
    overheatLatched = true;
    allRelaysOff();
    LOG_ERROR("ПЕРЕГРЕВ: нагрев заблокирован до перезапуска контроллера");
    return;
  }

  float temperatureError = (float)targetT - tempC;
  uint8_t currentStages = powerStages;
  uint8_t requestedStages = 0;

  // Первая ступень — 2 кВт. Для запуска из состояния OFF нужен запас 0.5 C,
  // а уже работающая первая ступень удерживается до достижения самой уставки.
  // Так формируется небольшой гистерезис и предотвращается частое щёлканье.
  if (currentStages == 0) {
    if (temperatureError > 0.5f) requestedStages = 1;
  } else if (temperatureError > 0.0f) {
    requestedStages = 1;
  }

  // Большое отставание задаёт базовую потребность в мощности.
  if (temperatureError >= HEATING_DEMAND_STAGE_2_C) requestedStages = 2;
  if (temperatureError >= HEATING_DEMAND_STAGE_3_C) requestedStages = 3;

  // Коррекция по фактической скорости изменения температуры.
  // При слабом росте и заметном отставании подключаем дополнительную ступень.
  if (waterTrendValid && temperatureError >= MIN_ERROR_FOR_TREND_BOOST_C) {
    if (waterTrendCPerMin < TREND_LOW_C_PER_MIN && currentStages <= 1) {
      if (requestedStages < 2) requestedStages = 2;
    }

    // Если две ступени уже работают, но рост практически остановился,
    // подключаем третью. При отрицательном тренде это решение принимается
    // независимо от того, насколько велико отставание по температуре.
    if (currentStages >= 2 && waterTrendCPerMin <= TREND_STOP_C_PER_MIN) {
      requestedStages = 3;
    }

    // Если температура реально снижается, увеличиваем мощность на одну ступень
    // относительно текущей, если ещё есть резерв.
    if (waterTrendCPerMin <= TREND_FALLING_C_PER_MIN && currentStages < 3) {
      uint8_t fallingDemand = (uint8_t)(currentStages + 1);
      if (requestedStages < fallingDemand) requestedStages = fallingDemand;
    }
  }

  // При достижении или превышении целевой температуры отключаем нагрев сразу.
  if (temperatureError <= 0.0f) requestedStages = 0;

  // Снижаем мощность только когда отставание небольшое и вода уверенно нагревается.
  // Это не позволяет отключить ТЭНы слишком рано при большой тепловой нагрузке.
  if (waterTrendValid && waterTrendCPerMin >= TREND_GOOD_C_PER_MIN) {
    if (temperatureError < 7.0f && requestedStages > 2) requestedStages = 2;
    if (temperatureError < 3.0f && requestedStages > 1) requestedStages = 1;
  }

  // При небольшом остаточном отставании не держим все три ступени без необходимости.
  if (temperatureError < 2.0f && requestedStages > 1) requestedStages = 1;

  // Не меняем ступени чаще заданного интервала. При охлаждении разрешаем
  // более быстрое наращивание мощности, но всё равно с ограничением по времени.
  if (requestedStages != currentStages) {
    bool increasing = requestedStages > currentStages;
    uint32_t requiredPause = ADAPTIVE_STAGE_SWITCH_MS;
    if (increasing && waterTrendValid &&
        waterTrendCPerMin <= TREND_FALLING_C_PER_MIN) {
      requiredPause = ADAPTIVE_FAST_SWITCH_MS;
    }

    // Полное отключение при достижении уставки не задерживаем.
    bool reachedTarget = (temperatureError <= 0.0f);
    bool pauseElapsed = (lastAdaptiveSwitchAt == 0) ||
                        ((uint32_t)(millis() - lastAdaptiveSwitchAt) >= requiredPause);

    if (reachedTarget) {
      setRelayOutputs(false, false, false);
      return;
    }

    if (pauseElapsed) {
      // За один шаг переключаем только одну ступень — это уменьшает броски
      // нагрузки на электросеть и износ коммутационных элементов.
      uint8_t nextStages = currentStages;
      if (requestedStages > currentStages) nextStages++;
      else if (requestedStages < currentStages) nextStages--;

      Serial.printf("[ADAPTIVE] Ошибка=%.2f C; тренд=", temperatureError);
      if (waterTrendValid) Serial.printf("%.3f C/min", waterTrendCPerMin);
      else Serial.print("ожидание окна измерений");
      Serial.printf("; ступени %u -> %u; мощность %u -> %u kW\n",
                    currentStages, nextStages,
                    (unsigned int)(currentStages * 2),
                    (unsigned int)(nextStages * 2));

      setRelayOutputs(nextStages >= 1, nextStages >= 2, nextStages >= 3);
    }
  }
}

// ============================================================================
// 7. ДАТЧИК DS18B20 — НЕБЛОКИРУЮЩЕЕ ИЗМЕРЕНИЕ
// ============================================================================

void startTemperatureConversion() {
  LOG_DEBUG("startTemperatureConversion(): запрос измерения DS18B20");
  temperatureSensor.requestTemperatures();
  sensorRequestAt = millis();
  lastSensorRequestAt = sensorRequestAt;
  sensorConversionPending = true;
}

void processTemperatureSensor() {
  uint32_t now = millis();

  // Читаем результат только после завершения преобразования.
  if (sensorConversionPending &&
      (uint32_t)(now - sensorRequestAt) >= SENSOR_CONVERSION_MS) {

    float reading = temperatureSensor.getTempCByIndex(0);
    sensorConversionPending = false;

    // DS18B20 возвращает DEVICE_DISCONNECTED_C (-127) при потере связи.
    // Также отбрасываем значения вне физического диапазона датчика.
    bool valid = (reading != DEVICE_DISCONNECTED_C) &&
                 !isnan(reading) &&
                 reading >= -55.0f &&
                 reading <= 125.0f;

    if (valid) {
      tempC = reading;
      sensorOk = true;
      Serial.printf("[%10lu ms] [DS18B20] Температура: %.2f C\n", (unsigned long)millis(), tempC);
      lastGoodSensorAt = now;
      recordWaterTemperatureTrend(tempC, now); // Обновляем скользящий тренд нагрева.

      // Защёлка перегрева устанавливается немедленно при получении такого показания.
      if (tempC >= MAX_WATER_TEMP_C && !overheatLatched) {
        overheatLatched = true;
        allRelaysOff();
        LOG_ERROR("DS18B20: достигнут аварийный предел температуры; все реле отключены");
      }
    } else {
      sensorOk = false;
      resetWaterTrend();
      allRelaysOff();
      LOG_ERROR("DS18B20: датчик отключён или вернул недопустимое значение");
    }
  }

  // Если новые корректные данные слишком долго не поступают — безопасное состояние.
  if (lastGoodSensorAt != 0 &&
      (uint32_t)(now - lastGoodSensorAt) > 3000) {
    if (sensorOk) LOG_ERROR("DS18B20: нет корректного измерения более 3 секунд");
    sensorOk = false;
    resetWaterTrend();
    allRelaysOff();
  }

  // Запрашиваем следующее преобразование раз в секунду.
  if (!sensorConversionPending &&
      (uint32_t)(now - lastSensorRequestAt) >= SENSOR_REQUEST_MS) {
    startTemperatureConversion();
  }
}

// ============================================================================
// 8. ЭНКОДЕР
// ============================================================================

void processEncoder() {
  // Считываем две фазы энкодера. По результатам теста обе линии в покое HIGH,
  // а при вращении кратковременно переходят в LOW.
  uint8_t s1 = (uint8_t)digitalRead(PIN_ENC_S1);
  uint8_t s2 = (uint8_t)digitalRead(PIN_ENC_S2);
  uint8_t currentState = (s1 << 1) | s2; // S1 — старший бит, S2 — младший бит.

  // Формируем индекс по предыдущему и текущему состояниям для таблицы квадратуры.
  uint8_t index = (encoderPreviousState << 2) | currentState;
  int8_t transition = ENCODER_TRANSITIONS[index];

  // При корректном вращении переходы накапливаются до полного шага (4 фронта).
  // Переходы с пропуском/дребезгом, не соответствующие таблице, дают 0.
  if (transition != 0) {
    encoderQuarterSteps += transition;
#if DEBUG_ENCODER_EDGES
    Serial.printf("[%10lu ms] [ENCODER EDGE] S1=%u S2=%u, state=%u, delta=%d, accumulator=%d\n",
                  (unsigned long)millis(), s1, s2, currentState,
                  transition, encoderQuarterSteps);
#endif
  }
  encoderPreviousState = currentState; // Текущее состояние становится предыдущим для следующего опроса.

  // При необходимости меняем направление программно, не меняя провода.
  int8_t directionSteps = encoderQuarterSteps;
#if ENCODER_REVERSE_DIRECTION
  directionSteps = -directionSteps;
#endif

  // Один полный квадратурный цикл соответствует одному шагу ручки.
  if (directionSteps >= 4) {
    if (!automaticMode) setTargetTemperature(manualWaterTargetT + 1, false); // Ручная уставка воды.
    encoderQuarterSteps = 0;                  // Сбрасываем накопитель после полного шага.
    Serial.printf("[%10lu ms] [ENCODER] Поворот вправо: режим=%s, ручная уставка=%d C\n",
                  (unsigned long)millis(), automaticMode ? "AUTO" : "MANUAL", manualWaterTargetT);
  } else if (directionSteps <= -4) {
    if (!automaticMode) setTargetTemperature(manualWaterTargetT - 1, false); // Ручная уставка воды.
    encoderQuarterSteps = 0;                  // Сбрасываем накопитель после полного шага.
    Serial.printf("[%10lu ms] [ENCODER] Поворот влево: режим=%s, ручная уставка=%d C\n",
                  (unsigned long)millis(), automaticMode ? "AUTO" : "MANUAL", manualWaterTargetT);
  }

  // Отдельно опрашиваем кнопку KEY. По тесту она HIGH в покое и LOW при нажатии.
  bool keyNow = digitalRead(PIN_ENC_KEY);
  uint32_t now = millis();

  // Принимаем изменение только если оно сохраняется дольше интервала антидребезга.
  if (keyNow != encoderButtonPrevious &&
      (uint32_t)(now - encoderButtonChangedAt) >= ENCODER_DEBOUNCE_MS) {
    encoderButtonChangedAt = now;             // Запоминаем время подтверждённого изменения.
    encoderButtonPrevious = keyNow;           // Обновляем последнее стабильное состояние.

    Serial.printf("[%10lu ms] [ENCODER KEY] %s\n",
                  (unsigned long)now, keyNow == LOW ? "нажата" : "отпущена");

    if (keyNow == LOW) {
      setAutomaticMode(!automaticMode, "кнопка энкодера");
      // Сохраняем резервную ручную уставку при каждом переключении режима.
      saveTargetTemperature();
    }
  }
}

// ============================================================================
// 9. BLUETOOTH CLASSIC SPP
// ============================================================================

// Запуск Bluetooth-сервера. Выполняется независимо от Wi-Fi и MQTT.
void startBluetooth() {
  LOG_INFO("Bluetooth: запуск сервера Classic SPP");

  // Инициализируем SPP с именем, которое будет отображаться на пульте.
  if (!SerialBT.begin(BT_DEVICE_NAME)) {
    bluetoothStarted = false;
    LOG_ERROR("Bluetooth: не удалось запустить SPP-сервер");
    return;
  }

  // Устанавливаем PIN сопряжения. PIN не заменяет прикладную проверку команд.
  SerialBT.setPin(BT_PAIR_PIN);
  bluetoothStarted = true;

  // Выводим Bluetooth MAC основного контроллера для диагностики и ручного поиска.
  const uint8_t *btMac = esp_bt_dev_get_address();
  if (btMac != nullptr) {
    Serial.printf("[BLUETOOTH] MAC=%02X:%02X:%02X:%02X:%02X:%02X\n",
                  btMac[0], btMac[1], btMac[2], btMac[3], btMac[4], btMac[5]);
  }

  Serial.printf("[BLUETOOTH] SPP server started; name=%s; pairing PIN=%s\n",
                BT_DEVICE_NAME, BT_PAIR_PIN);
  LOG_INFO("Bluetooth: ожидаю подключение пульта");
}

// Отправляет пульту одну строку JSON с текущим состоянием котла.
void sendBluetoothStatus() {
  if (!bluetoothStarted || !SerialBT.hasClient()) return;

  char waterTemp[16];
  if (sensorOk) snprintf(waterTemp, sizeof(waterTemp), "%.1f", tempC);
  else snprintf(waterTemp, sizeof(waterTemp), "null");

  char message[480];
  char roomTempText[16];
  if (controlRoomTemperatureValid) snprintf(roomTempText, sizeof(roomTempText), "%.1f", controlRoomTemperature);
  else snprintf(roomTempText, sizeof(roomTempText), "null");
  snprintf(message, sizeof(message),
           "{\"type\":\"status\",\"version\":\"%s\",\"water_temp\":%s,"
           "\"target_water_temp\":%d,\"manual_water_target_temp\":%d,\"room_target_temp\":%.1f,\"control_mode\":\"%s\",\"room_temp\":%s,\"room_source\":\"%s\",\"stages\":%u,"
           "\"relay1\":%s,\"relay2\":%s,\"relay3\":%s,"
           "\"sensor_ok\":%s,\"heating_disabled\":%s,"
           "\"overheat\":%s,\"wifi_connected\":%s,\"mqtt_connected\":%s}\n",
           FIRMWARE_VERSION, waterTemp, targetT, manualWaterTargetT, roomTargetTemperature,
           automaticMode ? "AUTO" : "MANUAL", roomTempText,
           controlRoomSource.c_str(), powerStages,
           relay1State ? "true" : "false",
           relay2State ? "true" : "false",
           relay3State ? "true" : "false",
           sensorOk ? "true" : "false",
           heatingDisabled ? "true" : "false",
           overheatLatched ? "true" : "false",
           WiFi.isConnected() ? "true" : "false",
           mqtt.connected() ? "true" : "false");
  SerialBT.print(message);
}

// Обрабатывает команду, полученную от пульта.
// Протокол: SET_TARGET=55, SET_DISABLE=1, SET_DISABLE=0, GET_STATUS.
void handleBluetoothCommand(char *command) {
  String cmd(command);
  cmd.trim();
  if (cmd.length() == 0) return;

  Serial.printf("[%10lu ms] [BT RX] %s\n", (unsigned long)millis(), cmd.c_str());

  if (cmd.startsWith("SET_TARGET=")) {
    const char *valueText = cmd.c_str() + 11;
    char *endPtr = nullptr;
    long value = strtol(valueText, &endPtr, 10);
    while (endPtr != nullptr && (*endPtr == ' ' || *endPtr == '\r' || *endPtr == '\n')) endPtr++;

    if (endPtr == valueText || endPtr == nullptr || *endPtr != '\0') {
      SerialBT.println("{\"type\":\"ack\",\"command\":\"SET_TARGET\",\"ok\":false,\"error\":\"invalid_value\"}");
      LOG_ERROR("Bluetooth: некорректное значение SET_TARGET");
      return;
    }

    // Ограничиваем long до преобразования в int, чтобы исключить переполнение.
    if (value < MIN_SETPOINT_C) value = MIN_SETPOINT_C;
    if (value > MAX_SETPOINT_C) value = MAX_SETPOINT_C;
    // Уставка ограничивается существующим безопасным диапазоном 0..90 C.
    setTargetTemperature((int)value, true);
    SerialBT.printf("{\"type\":\"ack\",\"command\":\"SET_TARGET\",\"ok\":true,\"value\":%d}\n", manualWaterTargetT);
    return;
  }

  // Комнатная уставка от CYD: SET_ROOM_TARGET=22.5
  // Основной контроллер является единственным постоянным хранилищем уставки.
  if (cmd.startsWith("SET_ROOM_TARGET=")) {
    const char *valueText = cmd.c_str() + 16; // Пропускаем весь префикс SET_ROOM_TARGET=.
    char *endPtr = nullptr;
    float value = strtof(valueText, &endPtr);

    while (endPtr != nullptr && (*endPtr == ' ' || *endPtr == '\t' ||
                                 *endPtr == '\r' || *endPtr == '\n')) {
      endPtr++;
    }

    if (endPtr == valueText || endPtr == nullptr || *endPtr != '\0' ||
        !isfinite(value) ||
        value < ROOM_TARGET_MIN_C || value > ROOM_TARGET_MAX_C) {
      SerialBT.println("{\"type\":\"ack\",\"command\":\"SET_ROOM_TARGET\",\"ok\":false,\"error\":\"invalid_value\"}");
      LOG_ERROR("Bluetooth: некорректная комнатная уставка (ожидается 5.0...35.0 C)");
      return;
    }

    if (!setRoomTargetTemperature(value, true)) {
      SerialBT.println("{\"type\":\"ack\",\"command\":\"SET_ROOM_TARGET\",\"ok\":false,\"error\":\"invalid_value\"}");
      return;
    }

    SerialBT.printf("{\"type\":\"ack\",\"command\":\"SET_ROOM_TARGET\",\"ok\":true,\"value\":%.1f}\n",
                    roomTargetTemperature);
    // Отправляем обновлённую телеметрию немедленно, не дожидаясь секундного таймера.
    sendBluetoothStatus();
    return;
  }

  // Комнатная температура от CYD: ROOM_TEMP=21.50
  // Пока только принимаем, проверяем и выводим значение в журнал.
  // Важно: эта команда не меняет targetT, состояние реле или алгоритм нагрева.
  if (cmd.startsWith("ROOM_TEMP=")) {
    const char *valueText = cmd.c_str() + 10;
    char *endPtr = nullptr;
    float value = strtof(valueText, &endPtr);

    // Разрешаем только пробелы в конце строки; прочие символы запрещены.
    while (endPtr != nullptr && (*endPtr == ' ' || *endPtr == '\t' ||
                                 *endPtr == '\r' || *endPtr == '\n')) {
      endPtr++;
    }

    // Проверяем наличие числа, отсутствие лишних символов и физически
    // разумный рабочий диапазон комнатного датчика.
    if (endPtr == valueText || endPtr == nullptr || *endPtr != '\0' ||
        !isfinite(value) || value < -40.0f || value > 85.0f) {
      LOG_ERROR("Bluetooth: некорректное значение ROOM_TEMP (ожидается -40...85 C)");
      return;
    }

    // Если ранее было выведено предупреждение, новое корректное значение
    // означает восстановление потока данных от пульта.
    if (remoteRoomTemperatureStale) {
      Serial.println("[ROOM TEMP BT] OK: получение комнатной температуры от CYD восстановлено");
      remoteRoomTemperatureStale = false;
    }

    remoteRoomTemperature = value;
    remoteRoomTemperatureValid = true;
    remoteRoomTemperatureAt = millis();
    remoteRoomTemperatureEverReceived = true;
    updateRoomTemperatureSource();
    Serial.printf("[%10lu ms] [ROOM TEMP BT] Получено от CYD: %.2f C\n",
                  (unsigned long)remoteRoomTemperatureAt,
                  remoteRoomTemperature);
    return;
  }

  if (cmd.startsWith("SET_DISABLE=")) {
    String valueText = cmd.substring(12);
    valueText.trim();
    valueText.toLowerCase();
    bool requestedDisable;

    if (valueText == "1" || valueText == "true" || valueText == "on") requestedDisable = true;
    else if (valueText == "0" || valueText == "false" || valueText == "off") requestedDisable = false;
    else {
      SerialBT.println("{\"type\":\"ack\",\"command\":\"SET_DISABLE\",\"ok\":false,\"error\":\"invalid_value\"}");
      LOG_ERROR("Bluetooth: некорректное значение SET_DISABLE");
      return;
    }

    heatingDisabled = requestedDisable;
    if (heatingDisabled) allRelaysOff();
    SerialBT.printf("{\"type\":\"ack\",\"command\":\"SET_DISABLE\",\"ok\":true,\"value\":%s}\n",
                    heatingDisabled ? "true" : "false");
    Serial.printf("[BLUETOOTH] Запрет нагрева: %s\n", heatingDisabled ? "ВКЛ" : "ВЫКЛ");
    return;
  }

  if (cmd == "GET_STATUS") {
    sendBluetoothStatus();
    return;
  }

  SerialBT.println("{\"type\":\"error\",\"error\":\"unknown_command\"}");
  LOG_ERROR("Bluetooth: неизвестная команда");
}

// Неблокирующее чтение входящих строк Bluetooth.
// Контролирует только актуальность данных комнатного датчика CYD.
// Эта функция не меняет уставку, PID, состояние реле или управление нагревом.
void checkRemoteRoomTemperatureFreshness() {
  const uint32_t now = millis();
  const uint32_t referenceAt = remoteRoomTemperatureEverReceived
                                 ? remoteRoomTemperatureAt
                                 : bootAtForRoomTemperature;

  if ((uint32_t)(now - referenceAt) <= ROOM_TEMP_TIMEOUT_MS) return;

  if (!remoteRoomTemperatureStale) {
    remoteRoomTemperatureStale = true;
    if (remoteRoomTemperatureEverReceived) {
      Serial.printf("[ROOM TEMP BT] WARNING: данные CYD устарели — нет корректного обновления более %lu секунд\n",
                    (unsigned long)(ROOM_TEMP_TIMEOUT_MS / 1000));
    } else {
      Serial.printf("[ROOM TEMP BT] WARNING: от CYD ещё не получено ни одного корректного значения за %lu секунд\n",
                    (unsigned long)(ROOM_TEMP_TIMEOUT_MS / 1000));
    }
  }
}

void maintainBluetooth() {
  if (!bluetoothStarted) return;

  bool connectedNow = SerialBT.hasClient();
  if (connectedNow != bluetoothClientConnected) {
    bluetoothClientConnected = connectedNow;
    if (connectedNow) LOG_INFO("Bluetooth: пульт подключился");
    else LOG_INFO("Bluetooth: пульт отключился");
    lastBluetoothStatusAt = 0; // При новом соединении отправляем состояние без ожидания периода.
  }

  while (SerialBT.available()) {
    char c = (char)SerialBT.read();
    if (c == '\n') {
      bluetoothRxLine[bluetoothRxLength] = '\0';
      handleBluetoothCommand(bluetoothRxLine);
      bluetoothRxLength = 0;
    } else if (c != '\r') {
      if (bluetoothRxLength < sizeof(bluetoothRxLine) - 1) {
        bluetoothRxLine[bluetoothRxLength++] = c;
      } else {
        bluetoothRxLength = 0;
        LOG_ERROR("Bluetooth: входящая команда слишком длинная, буфер сброшен");
      }
    }
  }

  uint32_t now = millis();
  if (connectedNow && (uint32_t)(now - lastBluetoothStatusAt) >= BT_STATUS_PERIOD_MS) {
    lastBluetoothStatusAt = now;
    sendBluetoothStatus();
  }
}

// ============================================================================
// 10. MQTT
// ============================================================================

void mqttCallback(char *topic, byte *payload, unsigned int length) {
  Serial.printf("[%10lu ms] [MQTT RX] topic=%s, length=%u\n", (unsigned long)millis(), topic, length);

  if (strcmp(topic, TOPIC_HEATING_DISABLE) == 0) {
    bool requestedDisable = false;
    if (parseBooleanPayload(payload, length, requestedDisable)) {
      heatingDisabled = requestedDisable;
      if (heatingDisabled) allRelaysOff();
      Serial.print("MQTT heating disable: ");
      Serial.println(heatingDisabled ? "ON" : "OFF");
    } else LOG_ERROR("MQTT: некорректная команда heating/disable");
    return;
  }

  // Комнатная уставка от внешней системы. Только фактическое изменение
  // включает AUTO; retained-пакет с прежним значением режим не переключает.
  if (strcmp(topic, TOPIC_ROOM_SET_TEMP) == 0) {
    if (length == 0 || length > 20) { LOG_ERROR("MQTT: некорректная длина room setpoint"); return; }
    char valueText[24]; memcpy(valueText, payload, length); valueText[length] = '\0';
    char *endPtr = nullptr; float value = strtof(valueText, &endPtr);
    if (endPtr == valueText || *endPtr != '\0' || !isfinite(value) ||
        value < ROOM_TARGET_MIN_C || value > ROOM_TARGET_MAX_C) {
      LOG_ERROR("MQTT: комнатная уставка вне диапазона 5...35 C"); return;
    }
    if (!setRoomTargetTemperature(value, true)) return;
    Serial.printf("[MQTT] Комнатная уставка принята: %.1f C\n", roomTargetTemperature);
    return;
  }

  // Комнатная температура из умного дома — резервный источник относительно CYD.
  if (strcmp(topic, TOPIC_ROOM_CURRENT_TEMP) == 0) {
    if (length == 0 || length > 20) { LOG_ERROR("MQTT: некорректная длина room temperature"); return; }
    char valueText[24]; memcpy(valueText, payload, length); valueText[length] = '\0';
    char *endPtr = nullptr; float value = strtof(valueText, &endPtr);
    if (endPtr == valueText || *endPtr != '\0' || !isfinite(value) ||
        value < -40.0f || value > 85.0f) {
      LOG_ERROR("MQTT: некорректная комнатная температура"); return;
    }
    mqttRoomTemperature = value;
    mqttRoomTemperatureValid = true;
    mqttRoomTemperatureAt = millis();
    updateRoomTemperatureSource();
    Serial.printf("[ROOM TEMP MQTT] %.2f C\n", value);
  }
}

void subscribeMqttTopics() {
  // Подписываемся на запрет нагрева, комнатную температуру и комнатную уставку.
  bool disableSubscribed = mqtt.subscribe(TOPIC_HEATING_DISABLE);
  bool roomTempSubscribed = mqtt.subscribe(TOPIC_ROOM_CURRENT_TEMP);
  bool roomTargetSubscribed = mqtt.subscribe(TOPIC_ROOM_SET_TEMP);
  Serial.printf("[MQTT] Подписки: heating/disable=%s, room/current=%s, room/set=%s\n",
                disableSubscribed ? "OK" : "FAIL",
                roomTempSubscribed ? "OK" : "FAIL",
                roomTargetSubscribed ? "OK" : "FAIL");
  char roomBuffer[16];
  snprintf(roomBuffer, sizeof(roomBuffer), "%.1f", roomTargetTemperature);
  mqtt.publish(TOPIC_ROOM_SAVED_TEMP, roomBuffer, true);
}

void maintainMqttConnection() {
  if (!WiFi.isConnected() || mqttHost.length() == 0) return;
  if (mqtt.connected()) return;

  uint32_t now = millis();
  if ((uint32_t)(now - lastMqttAttemptAt) < MQTT_RETRY_PERIOD_MS) return;
  lastMqttAttemptAt = now;

  String clientId = "ESP32-Boiler-" + String((uint32_t)ESP.getEfuseMac(), HEX);
  Serial.printf("[%10lu ms] [MQTT] Подключение к %s:%u\n",
                (unsigned long)millis(), mqttHost.c_str(), mqttPort);

  if (mqtt.connect(clientId.c_str())) {
    LOG_INFO("MQTT: соединение установлено");
    subscribeMqttTopics();
  } else {
    Serial.printf("[%10lu ms] [MQTT] Ошибка подключения, state=%d\n",
                  (unsigned long)millis(), mqtt.state());
  }
}

void publishMqttData() {
  if (!mqtt.connected()) return;
  LOG_DEBUG("publishMqttData(): публикация телеметрии в MQTT");

  char buffer[32];

  if (sensorOk) {
    snprintf(buffer, sizeof(buffer), "%.1f", tempC);
    mqtt.publish(TOPIC_WATER_CURRENT_TEMP, buffer, true);
  } else {
    mqtt.publish(TOPIC_WATER_CURRENT_TEMP, "sensor_error", true);
  }

  snprintf(buffer, sizeof(buffer), "%d", targetT);
  mqtt.publish(TOPIC_WATER_SET_TEMP, buffer, true);

  snprintf(buffer, sizeof(buffer), "%.1f", roomTargetTemperature);
  mqtt.publish(TOPIC_ROOM_SAVED_TEMP, buffer, true);
  if (controlRoomTemperatureValid) {
    snprintf(buffer, sizeof(buffer), "%.2f", controlRoomTemperature);
    mqtt.publish(TOPIC_ROOM_USED_TEMP, buffer, true);
  }
  mqtt.publish(TOPIC_CONTROL_MODE, automaticMode ? "AUTO" : "MANUAL", true);

  snprintf(buffer, sizeof(buffer), "%u", powerStages);
  mqtt.publish(TOPIC_HEATING_POWER, buffer, true);

  // Публикуем текущее состояние запрета нагрева в согласованный топик.
  mqtt.publish(TOPIC_HEATING_DISABLE, heatingDisabled ? "1" : "0", true);
  mqtt.publish(TOPIC_STATUS, heatingDisabled ? "1" : "0", true);

  snprintf(buffer, sizeof(buffer), "%lu", (unsigned long)(millis() / 1000));
  mqtt.publish(TOPIC_UPTIME, buffer, true);

  if (WiFi.isConnected()) {
    String ip = WiFi.localIP().toString();
    mqtt.publish(TOPIC_IPADDR, ip.c_str(), true);
  }
}

// ============================================================================
// 11. WI-FI
// ============================================================================

// Обработчик событий Wi-Fi: сообщает о подключении, потере связи и получении IP.
void onWiFiEvent(WiFiEvent_t event) {
  switch (event) {
    case ARDUINO_EVENT_WIFI_STA_CONNECTED:
      LOG_INFO("Wi-Fi: подключение к точке доступа установлено");
      break;
    case ARDUINO_EVENT_WIFI_STA_GOT_IP:
      Serial.printf("[%10lu ms] [WIFI] Получен IP: %s, RSSI=%d dBm\n",
                    (unsigned long)millis(), WiFi.localIP().toString().c_str(), WiFi.RSSI());
      break;
    case ARDUINO_EVENT_WIFI_STA_DISCONNECTED:
      LOG_ERROR("Wi-Fi: соединение потеряно или подключение не удалось");
      break;
    case ARDUINO_EVENT_WIFI_AP_START:
      LOG_INFO("Wi-Fi AP: точка доступа запущена");
      break;
    case ARDUINO_EVENT_WIFI_AP_STOP:
      LOG_INFO("Wi-Fi AP: точка доступа остановлена");
      break;
    default:
      break; // Остальные события не выводим, чтобы не перегружать журнал.
  }
}

void startConfigurationAccessPoint() {
  accessPointMode = true;
  WiFi.disconnect(true);
  WiFi.mode(WIFI_AP);
  bool ok = WiFi.softAP(CONFIG_AP_SSID);

  LOG_INFO("Wi-Fi AP: точка настройки запущена");
  Serial.print("AP status: ");
  Serial.println(ok ? "OK" : "FAILED");
  Serial.print("Open http://");
  Serial.println(WiFi.softAPIP());

  if (!webStarted) {
    web.begin();
    webStarted = true;
    LOG_INFO("HTTP-сервер запущен в режиме AP");
  }
}

void startStationConnection() {
  accessPointMode = false;
  WiFi.setHostname(OTA_HOSTNAME);                   // Задаём имя до подключения к точке доступа.
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);

  if (wifiSsid.length() == 0) {
    LOG_INFO("Wi-Fi: SSID не сохранён, запускаю точку настройки");
    startConfigurationAccessPoint();
    return;
  }

  Serial.printf("[WIFI] Подключение к сети: %s\n", wifiSsid.c_str());

  WiFi.begin(wifiSsid.c_str(), wifiPassword.c_str());
  wifiConnectionStarted = true;
  lastWifiAttemptAt = millis();
}

void maintainWiFi() {
  if (accessPointMode) return;
  if (WiFi.isConnected()) {
    if (!webStarted) {
      web.begin();
      webStarted = true;
      Serial.print("Web dashboard: http://");
      Serial.println(WiFi.localIP());
    }
    return;
  }

  uint32_t now = millis();
  if (!wifiConnectionStarted ||
      (uint32_t)(now - lastWifiAttemptAt) >= WIFI_RETRY_PERIOD_MS) {
    LOG_INFO("Wi-Fi: повторная попытка подключения");
    WiFi.disconnect();
    WiFi.begin(wifiSsid.c_str(), wifiPassword.c_str());
    wifiConnectionStarted = true;
    lastWifiAttemptAt = now;
  }
}

// ============================================================================
// 11. OTA — ОБНОВЛЕНИЕ ПРОШИВКИ ПО WI-FI
// ============================================================================

// Запускает ArduinoOTA только в режиме Wi-Fi STA после получения IP.
// В режиме точки настройки WiFi Config OTA намеренно не запускается.
void maintainOTA() {
  // Если Wi-Fi пропал, останавливаем OTA-сервис и разрешаем запустить его
  // заново после следующего успешного подключения.
  if (!WiFi.isConnected() || accessPointMode) {
    if (otaStarted) {
      ArduinoOTA.end();
      otaStarted = false;
      LOG_INFO("OTA: сервис остановлен, Wi-Fi недоступен");
    }
    return;
  }

  // Однократная настройка и запуск OTA-сервера.
  if (!otaStarted) {
    ArduinoOTA.setHostname(OTA_HOSTNAME);             // Имя, отображаемое в Arduino IDE.
    ArduinoOTA.setPort(OTA_PORT);                     // TCP-порт службы OTA.
    ArduinoOTA.setPassword(OTA_PASSWORD);             // Защита загрузки паролем.

    // Перед началом записи новой прошивки обязательно отключаем нагрев.
    // heatingDisabled остаётся true до перезапуска, в том числе если OTA
    // завершится ошибкой или загрузка будет прервана.
    ArduinoOTA.onStart([]() {
      LOG_INFO("OTA: начато обновление прошивки; нагрев принудительно отключён");
      heatingDisabled = true;
      allRelaysOff();
    });

    ArduinoOTA.onEnd([]() {
      LOG_INFO("OTA: запись прошивки завершена; контроллер перезагрузится");
      allRelaysOff();
    });

    // Выводим прогресс каждые дополнительные 5 процентов, чтобы не засорять
    // Serial Monitor сообщениями на каждом сетевом пакете.
    ArduinoOTA.onProgress([](unsigned int progress, unsigned int total) {
      static uint8_t lastReported = 255;
      uint8_t percent = (total == 0) ? 0 : (uint8_t)((progress * 100U) / total);
      if (lastReported == 255 || percent >= (uint8_t)(lastReported + 5) || percent == 100) {
        Serial.printf("[%10lu ms] [OTA] Загрузка: %u%%\n",
                      (unsigned long)millis(), percent);
        lastReported = percent;
      }
    });

    ArduinoOTA.onError([](ota_error_t error) {
      allRelaysOff();
      heatingDisabled = true; // После ошибки OTA нагрев остаётся заблокирован до перезапуска.
      Serial.printf("[%10lu ms] [OTA ERROR] Код ошибки: %u\n",
                    (unsigned long)millis(), (unsigned int)error);
      if (error == OTA_AUTH_ERROR) LOG_ERROR("OTA: ошибка пароля/авторизации");
      else if (error == OTA_BEGIN_ERROR) LOG_ERROR("OTA: не удалось начать обновление");
      else if (error == OTA_CONNECT_ERROR) LOG_ERROR("OTA: ошибка соединения");
      else if (error == OTA_RECEIVE_ERROR) LOG_ERROR("OTA: ошибка приёма данных");
      else if (error == OTA_END_ERROR) LOG_ERROR("OTA: ошибка завершения записи");
    });

    ArduinoOTA.begin();                              // Запускаем сервис ArduinoOTA.
    otaStarted = true;
    Serial.printf("[%10lu ms] [OTA] Готово: hostname=%s.local, IP=%s, port=%u\n",
                  (unsigned long)millis(), OTA_HOSTNAME,
                  WiFi.localIP().toString().c_str(), OTA_PORT);
    LOG_INFO("OTA: устройство должно появиться в Arduino IDE в списке сетевых портов");
  }

  // Обрабатываем OTA-пакеты. Вызов должен выполняться постоянно из loop().
  ArduinoOTA.handle();
}

// ============================================================================
// 12. ВЕБ-ИНТЕРФЕЙС
// ============================================================================

// Страница настройки Wi-Fi/MQTT. Открывается в AP "WiFi Config".
const char CONFIG_PAGE[] PROGMEM = R"HTML(
<!doctype html><html lang="ru"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Настройка котла</title>
<style>
body{font-family:Arial;background:#20242a;color:#eee;max-width:520px;margin:25px auto;padding:16px}
.card{background:#303640;padding:20px;border-radius:12px}
input{box-sizing:border-box;width:100%;padding:11px;margin:6px 0 14px;border:0;border-radius:6px}
button{padding:12px 18px;border:0;border-radius:7px;background:#299d67;color:white;font-size:16px}
small{color:#bbb}
</style></head><body><div class="card">
<h2>Настройка контроллера котла — v4.0</h2>
<form method="POST" action="/save">
<label>Имя Wi-Fi сети (SSID)</label><input name="ssid" required maxlength="32" placeholder="Wi-Fi SSID">
<label>Пароль Wi-Fi</label><input name="pass" type="password" maxlength="63" placeholder="Пароль">
<label>Адрес MQTT-брокера</label><input name="mqtt" placeholder="192.168.1.10">
<label>Порт MQTT</label><input name="port" type="number" min="1" max="65535" value="1883">
<label>Начальная уставка, °C</label><input name="target" type="number" min="0" max="90" value="50">
<button type="submit">Сохранить и перезапустить</button>
</form>
<p><small>После сохранения контроллер перезапустится и подключится к указанной сети.</small></p>
</div></body></html>
)HTML";

// Основная панель с графиком температуры и состоянием ступеней.
const char DASHBOARD_PAGE[] PROGMEM = R"HTML(
<!doctype html><html lang="ru"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Термостат котла</title>
<style>
*{box-sizing:border-box}body{font-family:Arial;background:#20242a;color:#eee;margin:0;padding:16px}
main{max-width:760px;margin:auto}.card{background:#303640;border-radius:12px;padding:16px;margin:12px 0}
h2{margin:4px 0 14px}.big{font-size:32px;font-weight:bold}.muted{color:#aeb6c2}
input[type=range]{width:100%;accent-color:#36b878}
button{border:0;border-radius:7px;padding:11px 16px;margin:5px 5px 5px 0;background:#299d67;color:white;font-size:15px}
button.stop{background:#b84949}.stages{display:flex;gap:10px}.stage{flex:1;text-align:center;padding:12px 4px;border-radius:8px;background:#4b515b}
.stage.on{background:#237d55}.grid{display:grid;grid-template-columns:1fr 1fr;gap:10px}
canvas{width:100%;height:190px;background:#252a31;border-radius:8px}
</style></head><body><main>
<h2>Контроллер электрического котла — v4.0</h2>
<div class="grid">
<div class="card"><div class="muted">Температура теплоносителя</div><div class="big" id="current">--.- °C</div></div>
<div class="card"><div class="muted">Заданная температура</div><div class="big" id="target">-- °C</div></div>
</div>
<div class="card"><b>Уставка: <span id="setLabel">50</span> °C</b>
<input id="slider" type="range" min="0" max="90" value="50">
<button onclick="setTarget()">Записать уставку</button>
</div>
<div class="card"><b>Ступени нагрева</b><div class="stages">
<div class="stage" id="r1">ТЭН 1</div><div class="stage" id="r2">ТЭН 2</div><div class="stage" id="r3">ТЭН 3</div>
</div><p id="status" class="muted">Ожидание данных...</p>
<button class="stop" onclick="setDisable(1)">Отключить нагрев</button>
<button onclick="setDisable(0)">Разрешить нагрев</button>
</div>
<div class="card"><b>График температуры</b><canvas id="chart" width="700" height="190"></canvas>
<p class="muted">История собирается в браузере с момента открытия страницы.</p></div>
</main>
<script>
const slider=document.getElementById('slider'), label=document.getElementById('setLabel');
let points=[]; slider.oninput=()=>label.textContent=slider.value;
async function setTarget(){await fetch('/api/set?temp='+slider.value,{method:'POST'});refresh();}
async function setDisable(v){await fetch('/api/disable?value='+v,{method:'POST'});refresh();}
function draw(){
 const c=document.getElementById('chart'),x=c.getContext('2d'),w=c.width,h=c.height;
 x.clearRect(0,0,w,h);x.strokeStyle='#59616d';x.lineWidth=1;
 for(let i=1;i<4;i++){x.beginPath();x.moveTo(0,h*i/4);x.lineTo(w,h*i/4);x.stroke();}
 if(points.length<2)return;
 let vals=points.map(p=>p.t),min=Math.min(...vals)-2,max=Math.max(...vals)+2;if(max-min<4)max=min+4;
 x.strokeStyle='#42c987';x.lineWidth=2;x.beginPath();
 points.forEach((p,i)=>{let px=i*w/119,py=h-(p.t-min)/(max-min)*h;if(i===0)x.moveTo(px,py);else x.lineTo(px,py);});x.stroke();
}
async function refresh(){
 try{
  const r=await fetch('/api/status'),d=await r.json();
  document.getElementById('current').textContent=d.sensorOk?d.temp.toFixed(1)+' °C':'ОШИБКА';
  document.getElementById('target').textContent=d.target+' °C';
  slider.value=d.target;label.textContent=d.target;
  ['r1','r2','r3'].forEach((id,i)=>document.getElementById(id).classList.toggle('on',d.relays[i]));
  let s=d.overheat?'АВАРИЯ ПЕРЕГРЕВА — требуется перезапуск':
    (!d.sensorOk?'Ошибка датчика — нагрев заблокирован':
    (d.disabled?'Нагрев отключён':('Режим '+d.mode+'; нагрев разрешён; ступеней: '+d.power)));
  document.getElementById('status').textContent=s;
  if(d.sensorOk){points.push({t:d.temp});if(points.length>120)points.shift();draw();}
 }catch(e){document.getElementById('status').textContent='Нет связи с контроллером';}
}
refresh();setInterval(refresh,2000);
</script></body></html>
)HTML";

void handleRoot() {
  LOG_DEBUG("HTTP GET /");
  if (accessPointMode) {
    web.send_P(200, "text/html; charset=utf-8", CONFIG_PAGE);
  } else {
    web.send_P(200, "text/html; charset=utf-8", DASHBOARD_PAGE);
  }
}

void handleSaveConfiguration() {
  LOG_INFO("HTTP POST /save: получена форма настроек");
  if (!web.hasArg("ssid")) {
    web.send(400, "text/plain; charset=utf-8", "SSID is required");
    return;
  }

  wifiSsid = web.arg("ssid");
  wifiPassword = web.arg("pass");
  mqttHost = web.arg("mqtt");

  long portValue = web.arg("port").toInt();
  if (portValue < 1 || portValue > 65535) portValue = DEFAULT_MQTT_PORT;
  mqttPort = (uint16_t)portValue;

  int newTarget = web.arg("target").toInt();
  setTargetTemperature(newTarget, false);
  saveConfiguration();

  web.send(200, "text/html; charset=utf-8",
    "<!doctype html><html><meta charset='utf-8'><body style='font-family:Arial;background:#20242a;color:white;padding:25px'>"
    "<h2>Настройки сохранены</h2><p>Контроллер перезапускается...</p></body></html>");

  delay(800);
  ESP.restart();
}

void handleApiStatus() {
  LOG_DEBUG("HTTP GET /api/status");
  String json = "{";
  json += "\"sensorOk\":" + String(sensorOk ? "true" : "false") + ",";
  json += "\"temp\":" + jsonTemperature() + ",";
  json += "\"target\":" + String(targetT) + ",";
  json += "\"manualTarget\":" + String(manualWaterTargetT) + ",";
  json += "\"mode\":\"" + String(automaticMode ? "AUTO" : "MANUAL") + "\",";
  json += "\"roomTarget\":" + String(roomTargetTemperature, 1) + ",";
  json += "\"roomTemp\":" + (controlRoomTemperatureValid ? String(controlRoomTemperature, 1) : String("null")) + ",";
  json += "\"power\":" + String(powerStages) + ",";
  json += "\"relays\":[" + String(relay1State ? "true" : "false") + ",";
  json += String(relay2State ? "true" : "false") + ",";
  json += String(relay3State ? "true" : "false") + "],";
  json += "\"disabled\":" + String(heatingDisabled ? "true" : "false") + ",";
  json += "\"overheat\":" + String(overheatLatched ? "true" : "false");
  json += "}";
  web.send(200, "application/json", json);
}

void handleApiSetTarget() {
  LOG_INFO("HTTP POST /api/set: изменение уставки через веб-интерфейс");
  if (!web.hasArg("temp")) {
    web.send(400, "text/plain", "Missing temp");
    return;
  }
  setTargetTemperature(web.arg("temp").toInt(), true);
  web.send(200, "text/plain", "OK");
}

void handleApiDisable() {
  LOG_INFO("HTTP POST /api/disable: изменение разрешения нагрева");
  if (!web.hasArg("value")) {
    web.send(400, "text/plain", "Missing value");
    return;
  }
  heatingDisabled = (web.arg("value").toInt() != 0);
  Serial.printf("[WEB] Запрет нагрева: %s\n", heatingDisabled ? "ВКЛ" : "ВЫКЛ");
  if (heatingDisabled) allRelaysOff();
  web.send(200, "text/plain", "OK");
}

void setupWebServerRoutes() {
  web.on("/", HTTP_GET, handleRoot);
  web.on("/save", HTTP_POST, handleSaveConfiguration);
  web.on("/api/status", HTTP_GET, handleApiStatus);
  web.on("/api/set", HTTP_POST, handleApiSetTarget);
  web.on("/api/disable", HTTP_POST, handleApiDisable);
  web.onNotFound([]() {
    web.send(404, "text/plain", "Not found");
  });
}

// ============================================================================
// 14. SETUP
// ============================================================================

void setup() {
  // ЭТАП 1. Настраиваем релейные GPIO как выходы до запуска остальных подсистем.
  pinMode(PIN_RELAY_1, OUTPUT);                         // GPIO первой ступени — выход.
  pinMode(PIN_RELAY_2, OUTPUT);                         // GPIO второй ступени — выход.
  pinMode(PIN_RELAY_3, OUTPUT);                         // GPIO третьей ступени — выход.
  digitalWrite(PIN_RELAY_1, RELAY_OFF);                 // Физически выключаем первое реле.
  digitalWrite(PIN_RELAY_2, RELAY_OFF);                 // Физически выключаем второе реле.
  digitalWrite(PIN_RELAY_3, RELAY_OFF);                 // Физически выключаем третье реле.

  // ЭТАП 2. Запускаем UART для диагностического журнала.
  Serial.begin(115200);                                 // Скорость должна совпадать с Serial Monitor.
  bootAtForRoomTemperature = millis();                  // Начинаем отсчёт ожидания комнатной температуры CYD.
  delay(150);                                           // Даём USB-UART время открыться.
  Serial.println();                                     // Отделяем запуск от предыдущего вывода.
  LOG_INFO("====================================================");
  Serial.printf("[INFO] ESP32 boiler thermostat: START, firmware v%s\n", FIRMWARE_VERSION);
  LOG_INFO("Реле active-HIGH; при старте все выходы LOW/OFF");
  Serial.printf("[BOOT] Chip model=%s, revision=%u, CPU=%u MHz\n",
                ESP.getChipModel(), ESP.getChipRevision(), ESP.getCpuFreqMHz());

  // Bluetooth запускается независимо от Wi-Fi: пульт сможет работать и без роутера.
  startBluetooth();

  // ЭТАП 3. Настраиваем входы энкодера и кнопку режима настройки.
  LOG_INFO("SETUP 3: настройка входов энкодера и Wi-Fi setup");
  pinMode(PIN_ENC_S1, INPUT_PULLUP);                    // Вход фазы S1; подтяжка удерживает HIGH в покое.
  pinMode(PIN_ENC_S2, INPUT_PULLUP);                    // Вход фазы S2; подтяжка удерживает HIGH в покое.
  pinMode(PIN_ENC_KEY, INPUT_PULLUP);                   // Вход KEY; LOW означает нажатие.
  pinMode(PIN_SETUP, INPUT_PULLUP);                     // Кнопка запуска точки настройки Wi-Fi.
  encoderPreviousState = (digitalRead(PIN_ENC_S1) << 1) | digitalRead(PIN_ENC_S2); // Начальное состояние фаз.
  encoderButtonPrevious = digitalRead(PIN_ENC_KEY);     // Начальное состояние KEY.
  encoderButtonChangedAt = millis();                    // Старт таймера антидребезга кнопки.
  Serial.printf("[ENCODER INIT] S1(GPIO%d)=%u, S2(GPIO%d)=%u, KEY(GPIO%d)=%u\n",
                PIN_ENC_S1, digitalRead(PIN_ENC_S1), PIN_ENC_S2, digitalRead(PIN_ENC_S2),
                PIN_ENC_KEY, digitalRead(PIN_ENC_KEY));
  LOG_INFO("SETUP 3: входы энкодера настроены (HIGH покой, LOW активен)");
#if ENCODER_REVERSE_DIRECTION
  LOG_INFO("Энкодер: направление декодирования инвертировано");
#else
  LOG_INFO("Энкодер: стандартное направление декодирования");
#endif

  // ЭТАП 4. Запускаем I2C и OLED. Маркеры помогают найти зависание на дисплее.
#if defined(DISPLAY_SSD1306_64X48)
  LOG_INFO("OLED model: SSD1306 64x48");
#else
  LOG_INFO("OLED model: SH1106 128x64");
#endif
  LOG_INFO("SETUP 4.1: запуск I2C (SDA=21, SCL=22)");
  Wire.begin(PIN_OLED_SDA, PIN_OLED_SCL);                // Назначаем выводы I2C ESP32.
  LOG_INFO("SETUP 4.2: I2C запущен");
  LOG_INFO("SETUP 4.3: инициализация OLED");
  oled.begin();                                         // Инициализируем выбранную модель дисплея.
  LOG_INFO("SETUP 4.4: OLED инициализирован");
  oled.setContrast(180);                                // Устанавливаем контраст OLED.
  drawDisplay();                                        // Выводим стартовую информацию.
  LOG_INFO("SETUP 4.5: первый кадр OLED выведен");

  // ЭТАП 5. Загружаем настройки из NVS.
  LOG_INFO("SETUP 5: загрузка Preferences/NVS");
  loadConfiguration();                                  // Получаем Wi-Fi, MQTT и уставку.
  LOG_INFO("SETUP 5: Preferences загружены");

  // ЭТАП 6. Инициализируем DS18B20 без блокирующего ожидания преобразования.
  LOG_INFO("SETUP 6: инициализация DS18B20");
  temperatureSensor.begin();                            // Ищем датчики на шине OneWire.
  Serial.printf("[DS18B20] Найдено устройств: %u\n", temperatureSensor.getDeviceCount());
  temperatureSensor.setResolution(12);                  // Устанавливаем точность 12 бит.
  temperatureSensor.setWaitForConversion(false);        // Не блокируем выполнение на время измерения.
  startTemperatureConversion();                         // Запускаем первое измерение.
  LOG_INFO("SETUP 6: запрос первого измерения отправлен");

  // ЭТАП 7. Настраиваем MQTT-клиент, даже если Wi-Fi пока не подключён.
  LOG_INFO("SETUP 7: настройка MQTT-клиента");
  mqtt.setServer(mqttHost.c_str(), mqttPort);            // Указываем адрес и порт брокера.
  mqtt.setCallback(mqttCallback);                       // Назначаем обработчик входящих сообщений.
  mqtt.setBufferSize(512);                              // Увеличиваем буфер MQTT-пакета.
  LOG_INFO("SETUP 7: MQTT-клиент настроен");

  // ЭТАП 8. Регистрируем HTTP-маршруты веб-интерфейса.
  LOG_INFO("SETUP 8: регистрация HTTP-маршрутов");
  setupWebServerRoutes();                               // Настраиваем обработчики URL.
  LOG_INFO("SETUP 8: HTTP-маршруты зарегистрированы");

  // ЭТАП 9. Подписываемся на события Wi-Fi до начала подключения.
  WiFi.onEvent(onWiFiEvent);                            // Получаем события подключения и отключения.
  LOG_INFO("SETUP 9: обработчик событий Wi-Fi зарегистрирован");

  // ЭТАП 10. Выбираем режим AP или подключение к существующей сети.
  if (digitalRead(PIN_SETUP) == LOW || wifiSsid.length() == 0) { // Кнопка нажата или SSID отсутствует.
    LOG_INFO("SETUP 10: выбран режим точки настройки Wi-Fi");
    startConfigurationAccessPoint();                    // Поднимаем AP WiFi Config.
  } else {
    LOG_INFO("SETUP 10: запускаю подключение к сохранённой Wi-Fi сети");
    startStationConnection();                           // Начинаем подключение в режиме STA.
  }

  // ЭТАП 11. Обновляем OLED после выбора сетевого режима.
  drawDisplay();                                        // Показываем текущий режим.
  LOG_INFO("SETUP COMPLETE: запуск завершён, перехожу в loop()");
}

// ============================================================================
// 15. ОСНОВНОЙ ЦИКЛ
// ============================================================================

void loop() {
  uint32_t now = millis(); // Текущее время для неблокирующих периодических задач.

  // Веб-сервер обрабатывается часто, без длинных задержек.
  if (webStarted) web.handleClient();

  // Поддерживаем Wi-Fi и MQTT без бесконечных блокирующих циклов.
  maintainWiFi();
  maintainOTA();                                  // Обслуживаем OTA при подключённом Wi-Fi STA.
  maintainBluetooth();                            // Принимаем команды пульта и отправляем телеметрию.
  checkRemoteRoomTemperatureFreshness();           // Диагностируем потерю свежести комнатных данных (60 секунд).

  if (WiFi.isConnected()) {
    if (!webStarted) {
      web.begin();
      webStarted = true;
      Serial.print("Web dashboard: http://");
      Serial.println(WiFi.localIP());
    }

    if (mqtt.connected()) mqtt.loop();
    maintainMqttConnection();
  }

  // Опрос энкодера выполняется постоянно.
  processEncoder();

  // Датчик работает в режиме неблокирующего преобразования.
  processTemperatureSensor();

  // Управление реле с исходным периодом 1 секунда.
  if ((uint32_t)(now - lastControlAt) >= CONTROL_PERIOD_MS) {
    lastControlAt = now;
    updateRoomPID();
    controlHeating();
  }

  // Обновление OLED.
  if ((uint32_t)(now - lastDisplayAt) >= DISPLAY_PERIOD_MS) {
    lastDisplayAt = now;
    drawDisplay();

    Serial.printf("[STATUS v%s] Temp: ", FIRMWARE_VERSION);
    if (sensorOk) Serial.print(tempC, 1);
    else Serial.print("ERROR");
    Serial.print(" C | Target: ");
    Serial.print(targetT);
    Serial.print(" C | Mode: ");
    Serial.print(automaticMode ? "AUTO" : "MANUAL");
    Serial.print(" | ManualTarget: ");
    Serial.print(manualWaterTargetT);
    Serial.print(" C | RoomTarget: ");
    Serial.print(roomTargetTemperature, 1);
    Serial.print(" C | Disable: ");
    Serial.print(heatingDisabled);
    Serial.print(" | Power: ");
    Serial.print(powerStages);
    Serial.print(" (kW=");
    Serial.print(powerStages * 2);
    Serial.print(") | Trend: ");
    if (waterTrendValid) Serial.print(waterTrendCPerMin, 3);
    else Serial.print("WAIT");
    Serial.print(" C/min | Overheat: ");
    Serial.println(overheatLatched);
  }

  // Публикация MQTT каждые 10 секунд.
  if ((uint32_t)(now - lastMqttPublishAt) >= MQTT_PUBLISH_PERIOD_MS) {
    lastMqttPublishAt = now;
    publishMqttData();
  }

  // Небольшая уступка планировщику ESP32. Это не задержка управления на секунды.
  delay(2);
}
