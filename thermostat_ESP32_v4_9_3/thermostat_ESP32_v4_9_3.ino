/*
  thermostat_ESP32_v4.9.3.ino
  Версия прошивки: 4.9.3
  Дата: 14.12.2026

  ИЗМЕНЕНИЯ ВЕРСИИ 4.9.3:
  - Возвращена однопоточная схема обслуживания из v4.7: отопление, Bluetooth,
    Wi-Fi, MQTT и OTA обслуживаются из основного loop().
  - Удалены отдельные задачи HeatingControl и NetworkServices, а также их
    выделенные стеки FreeRTOS. Это освобождает динамическую память ESP32.
  - Сохранены PID v4.7, адаптивное управление ступенями, защиты и локальный OLED.
  - Сохранены команды CYD CFG_WIFI, CFG_MQTT, GET_CONFIG, телеметрия и
    резервная температура PID из v4.9.
  - Сохранена работа Wi-Fi только в режиме STA; параметры задаются через CYD.
  - Добавлена периодическая диагностика свободной кучи и largest free block.
  - Уменьшен MQTT socket timeout до 1 секунды для сокращения сетевых задержек
    в общем цикле управления.

  ИЗМЕНЕНИЯ ВЕРСИИ 4.9:
  - Полностью удалены Wi-Fi AP, HTTP-сервер и веб-панель. Wi-Fi работает
    только в режиме STA и получает параметры от CYD по Bluetooth SPP.
  - Добавлены Bluetooth-команды настройки Wi-Fi, MQTT-брокера и резервной
    температуры PID; параметры сохраняются в NVS основного контроллера.
  - Добавлена телеметрия сетевого состояния для экрана статуса CYD.
  - При отсутствии свежих данных комнаты от CYD и MQTT более 60 секунд
    AUTO сохраняется, а уставка воды PID плавно переходит к резервной
    температуре (по умолчанию 40 C). При восстановлении источника PID
    автоматически возвращается к регулированию по комнатной температуре.
  - Удалены обработка кнопки настройки GPIO16 и все HTTP-маршруты.
  - Алгоритмы нагрева, защиты, MQTT-топики, OTA, Bluetooth и локальный UI
    OLED сохранены.

  ИЗМЕНЕНИЯ ВЕРСИИ 4.8:
  - v4.8.1: задача управления создаётся первой; отказ Bluetooth/сети не останавливает отопление.
  - v4.8.1: уменьшены стеки коммуникационных задач, добавлена диагностика свободной памяти.
  - Основной алгоритм управления отоплением вынесен в отдельную задачу FreeRTOS
    с высоким приоритетом на ядре 1. Она самостоятельно обслуживает DS18B20,
    PID, энкодер, OLED, аварийные защиты и реле.
  - Bluetooth Classic SPP вынесен в отдельную задачу на ядре 0 с приоритетом
    выше сетевой задачи. Обрыв/зависание Wi-Fi или MQTT не блокирует обработку
    команд и телеметрию CYD.
  - Wi-Fi STA, MQTT и OTA обслуживаются отдельной сетевой задачей на ядре 0.
  - Между задачами используются очереди FreeRTOS: команды передаются задаче
    управления, а коммуникации получают копии актуального состояния контроллера.
  - MQTT socket timeout ограничен двумя секундами; сетевые ожидания выполняются
    вне задачи управления и не задерживают опрос DS18B20 и управление реле.
  - Повторное подключение Wi-Fi больше не сопровождается регулярным
    принудительным WiFi.disconnect(); используется авто-переподключение и
    редкие запросы WiFi.reconnect().
  - Существующие алгоритмы PID/ступеней, уставки, MQTT-топики, команды CYD,
    распиновка, OLED и защиты сохранены.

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
  - Перед загрузкой прошивки убедитесь, что силовая часть находится в безопасном
    состоянии и исключено непреднамеренное включение ТЭНов.
  - После установки контролируйте первые циклы работы и фактические состояния
    силовых контакторов отдельно: текущая прошивка не имеет обратной связи
    от контакторов и отображает только команды GPIO.

  Распиновка ESP32-WROOM-32:
    DS18B20 DATA   GPIO 4  (подтяжка 4.7 кОм к 3.3 В)
    Реле ступени 1 GPIO 25
    Реле ступени 2 GPIO 26
    Реле ступени 3 GPIO 27
    Энкодер S1    GPIO 32 (фаза A, активный уровень LOW)
    Энкодер S2    GPIO 33 (фаза B, активный уровень LOW)
    Энкодер KEY   GPIO 13 (кнопка, активный уровень LOW)
    OLED SDA      GPIO 21
    OLED SCL      GPIO 22

  Библиотеки Arduino IDE:
    - U8g2
    - PubSubClient
    - ArduinoOTA (входит в пакет ESP32 Arduino Core)
    - BluetoothSerial (входит в пакет ESP32 Arduino Core для ESP32-WROOM-32)
    - OneWire
    - DallasTemperature
  Preferences, WiFi и Wire входят в пакет ESP32 Arduino Core.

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
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>
#include "esp_heap_caps.h"

// Предварительные объявления пользовательских типов для Arduino-препроцессора.
enum ControlCommandType : uint8_t;
struct ControllerSnapshot;

// ============================================================================
// ОТЛАДКА SERIAL MONITOR
// ============================================================================
// Откройте Serial Monitor в Arduino IDE и выберите скорость 115200 бод.
// DEBUG_ENABLED можно установить в 0, чтобы отключить подробные сообщения.
#define FIRMWARE_VERSION "4.9.3"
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

// Периоды опроса и обновления, миллисекунды.
static const uint32_t SENSOR_CONVERSION_MS = 800;  // DS18B20 при 12 битах — до 750 мс
static const uint32_t SENSOR_REQUEST_MS = 1000;
static const uint32_t CONTROL_PERIOD_MS = 1000;
static const uint32_t DISPLAY_PERIOD_MS = 1000;
static const uint32_t MQTT_PUBLISH_PERIOD_MS = 10000;
static const uint32_t MQTT_RETRY_PERIOD_MS = 5000;
static const uint32_t WIFI_RETRY_PERIOD_MS = 30000;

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
WiFiClient wifiClient;
PubSubClient mqtt(wifiClient);
BluetoothSerial SerialBT; // Bluetooth Classic SPP: основной ESP32 работает сервером.
OneWire oneWire(PIN_ONEWIRE);
DallasTemperature temperatureSensor(&oneWire);

// Предварительные объявления функций, которые вызываются до своих определений.
void setAutomaticMode(bool enabled, const char *reason);
void updateRoomTemperatureSource();
void updateRoomPID();
void maintainWiFi();
void maintainOTA();

// ============================================================================
// 3. ОЧЕРЕДЬ КОМАНД И СНИМОК СОСТОЯНИЯ
// ============================================================================

enum ControlCommandType : uint8_t {
  CMD_SET_WATER_TARGET = 1,
  CMD_SET_ROOM_TARGET,
  CMD_SET_HEATING_DISABLE,
  CMD_ROOM_TEMP_BT,
  CMD_ROOM_TEMP_MQTT
};

struct ControlCommand {
  ControlCommandType type;
  float value;
  bool flag;
};

// Снимок состояния для передачи телеметрии Bluetooth и MQTT.
// Он обновляется и читается последовательно из основного loop().
struct ControllerSnapshot {
  float waterTemp;
  float roomTemp;
  float roomTarget;
  float waterTrend;
  int waterTarget;
  int manualWaterTarget;
  uint8_t stages;
  bool sensorOk;
  bool roomTempValid;
  bool trendValid;
  bool automaticMode;
  bool heatingDisabled;
  bool overheat;
  bool relay1;
  bool relay2;
  bool relay3;
  bool wifiConnected;
  bool mqttConnected;
  char roomSource[8];
};

QueueHandle_t controlCommandQueue = nullptr;
ControllerSnapshot controllerSnapshot = {};
volatile bool wifiConnectedFlag = false;
volatile bool mqttConnectedFlag = false;
volatile bool otaSafetyLock = false;

bool enqueueControlCommand(ControlCommandType type, float value = 0.0f,
                           bool flag = false) {
  if (controlCommandQueue == nullptr) return false;
  ControlCommand command{type, value, flag};
  if (xQueueSend(controlCommandQueue, &command, 0) != pdTRUE) {
    LOG_ERROR("Очередь команд управления заполнена — команда не принята");
    return false;
  }
  return true;
}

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
uint32_t lastRoomSourceValidAt = 0;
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

bool wifiConnectionStarted = false;
bool otaStarted = false;             // OTA-сервис запущен после получения IP по Wi-Fi.
bool bluetoothStarted = false;        // Флаг успешного запуска Bluetooth SPP.
bool bluetoothClientConnected = false; // Последнее известное состояние подключения пульта.
uint32_t lastBluetoothStatusAt = 0;    // Время последней отправки телеметрии пульту.
char bluetoothRxLine[320];             // Буфер одной входящей команды от пульта.
uint8_t bluetoothRxLength = 0;         // Число принятых символов команды.

// Последняя комнатная температура от CYD. В AUTO это основной вход комнатного PID.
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
volatile bool wifiConfigurationChanged = false;
volatile bool mqttConfigurationChanged = false;
uint32_t lastMqttExchangeAt = 0;
volatile float safeWaterTargetC = 40.0f; // Настраиваемая резервная уставка; диапазон 20...60 C.
bool roomFallbackActive = false;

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
  return true;
}

// Сохраняет настройки Wi-Fi, MQTT, резервную температуру и ручную уставку.
void saveConfiguration(int manualTargetToSave) {
  LOG_INFO("saveConfiguration(): сохранение настроек");
  preferences.begin("boiler", false);                 // Открываем раздел NVS для записи.
  preferences.putString("ssid", wifiSsid);             // Сохраняем имя Wi-Fi сети.
  preferences.putString("pass", wifiPassword);         // Сохраняем пароль Wi-Fi.
  preferences.putString("mqtt", mqttHost);             // Сохраняем адрес MQTT-брокера.
  preferences.putUShort("port", mqttPort);             // Сохраняем порт MQTT.
  preferences.putFloat("safe_c", safeWaterTargetC);    // Сохраняем резервную уставку воды.
  preferences.putInt("target", manualTargetToSave);   // Сохраняем ручную уставку, а не временный PID-выход.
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
  safeWaterTargetC = preferences.getFloat("safe_c", 40.0f); // Резервная температура PID.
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
  safeWaterTargetC = constrain(safeWaterTargetC, 20.0f, 60.0f);
  Serial.printf("[NVS] SSID='%s', MQTT='%s:%u', water_target=%d C, room_target=%.1f C, fallback=%.1f C\n",
                wifiSsid.c_str(), mqttHost.c_str(), mqttPort,
                manualWaterTargetT, roomTargetTemperature, safeWaterTargetC);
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
  roomFallbackActive = false;
  lastRoomSourceValidAt = millis();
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
    // AUTO не отключаем. Если оба источника не дали свежих данных в течение
    // 60 секунд от входа в AUTO (или от последнего актуального измерения),
    // плавно переводим PID на безопасную резервную уставку воды.
    const uint32_t nowNoRoom = millis();
    const uint32_t referenceAt = roomSourceSeenInAuto ? lastRoomSourceValidAt : autoModeStartedAt;
    if ((uint32_t)(nowNoRoom - referenceAt) <= ROOM_SOURCE_TIMEOUT_MS) return;

    if (!roomFallbackActive) {
      roomFallbackActive = true;
      pidIntegral = 0.0f;
      pidPreviousRoomTemp = NAN;
      pidFilterInitialized = false;
      Serial.printf("[PID FALLBACK] Нет актуальной температуры комнаты >60 s; AUTO сохранён, резервная уставка воды %.1f C\n", safeWaterTargetC);
    }

    const uint32_t elapsedMs = (uint32_t)(nowNoRoom - pidLastAt);
    if (elapsedMs < 250) return;
    const float dtSeconds = constrain((float)elapsedMs / 1000.0f, 0.25f, 60.0f);
    if (!isfinite(pidSlewedWaterTarget)) pidSlewedWaterTarget = (float)targetT;
    const float maxStep = PID_WATER_TARGET_SLEW_C_PER_SEC * dtSeconds;
    const float difference = safeWaterTargetC - pidSlewedWaterTarget;
    if (difference > maxStep) pidSlewedWaterTarget += maxStep;
    else if (difference < -maxStep) pidSlewedWaterTarget -= maxStep;
    else pidSlewedWaterTarget = safeWaterTargetC;
    const int fallbackTarget = (int)lroundf(pidSlewedWaterTarget);
    if (fallbackTarget != targetT) {
      const int previousTarget = targetT;
      targetT = fallbackTarget;
      Serial.printf("[PID FALLBACK] Уставка воды: %d -> %d C (цель %.1f C)\n", previousTarget, targetT, safeWaterTargetC);
    }
    pidLastAt = nowNoRoom;
    return;
  }

  if (roomFallbackActive) {
    roomFallbackActive = false;
    pidIntegral = 0.0f;
    pidPreviousRoomTemp = NAN;
    pidFilteredRoomTemp = NAN;
    pidFilterInitialized = false;
    pidSlewedWaterTarget = (float)targetT;
    pidLastAt = millis();
    Serial.printf("[PID] Источник комнаты восстановлен (%s); возврат к комнатному PID\n", controlRoomSource.c_str());
  }
  roomSourceSeenInAuto = true;
  lastRoomSourceValidAt = millis();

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
  oled.drawStr(0, 7, wifiConnectedFlag ? "WIFI OK" : "WIFI --");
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
  oled.drawStr(0, 8, wifiConnectedFlag ? "WiFi connected" : "WiFi disconnected");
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
  else oled.print(wifiConnectedFlag ? "Network OK" : "No network");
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
  if (!sensorOk || heatingDisabled || overheatLatched || otaSafetyLock) {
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

// Формирует телеметрию из актуального снимка состояния контроллера.
void sendBluetoothStatus(const ControllerSnapshot &st) {
  if (!bluetoothStarted || !SerialBT.hasClient()) return;

  char waterTemp[16];
  if (st.sensorOk) snprintf(waterTemp, sizeof(waterTemp), "%.1f", st.waterTemp);
  else snprintf(waterTemp, sizeof(waterTemp), "null");

  char roomTempText[16];
  if (st.roomTempValid) snprintf(roomTempText, sizeof(roomTempText), "%.1f", st.roomTemp);
  else snprintf(roomTempText, sizeof(roomTempText), "null");

  // Подготавливаем JSON-безопасные строки в локальных буферах без временных
  // объектов String, чтобы не создавать лишнюю фрагментацию heap каждую секунду.
  char safeSsid[40] = {0};
  char safeMqttHost[70] = {0};
  for (unsigned int i = 0; i < wifiSsid.length() && i < sizeof(safeSsid) - 1; i++) {
    char c = wifiSsid[i]; safeSsid[i] = (c == '\"' || c == '\\') ? '_' : c;
  }
  for (unsigned int i = 0; i < mqttHost.length() && i < sizeof(safeMqttHost) - 1; i++) {
    char c = mqttHost[i]; safeMqttHost[i] = (c == '\"' || c == '\\') ? '_' : c;
  }
  IPAddress localIp = WiFi.localIP();
  char ipText[16];
  snprintf(ipText, sizeof(ipText), "%u.%u.%u.%u", localIp[0], localIp[1], localIp[2], localIp[3]);
  char message[640];
  snprintf(message, sizeof(message),
           "{\"type\":\"status\",\"version\":\"%s\",\"water_temp\":%s,"
           "\"target_water_temp\":%d,\"manual_water_target_temp\":%d,\"room_target_temp\":%.1f,\"control_mode\":\"%s\",\"room_temp\":%s,\"room_source\":\"%s\",\"stages\":%u,"
           "\"relay1\":%s,\"relay2\":%s,\"relay3\":%s,"
           "\"sensor_ok\":%s,\"heating_disabled\":%s,"
           "\"overheat\":%s,\"wifi_connected\":%s,\"mqtt_connected\":%s,"
           "\"wifi_ssid\":\"%s\",\"wifi_rssi\":%d,\"wifi_ip\":\"%s\","
           "\"mqtt_host\":\"%s\",\"mqtt_port\":%u,\"mqtt_last_ms\":%lu,\"safe_temp\":%.1f}\n",
           FIRMWARE_VERSION, waterTemp, st.waterTarget, st.manualWaterTarget,
           st.roomTarget, st.automaticMode ? "AUTO" : "MANUAL", roomTempText,
           st.roomSource, st.stages,
           st.relay1 ? "true" : "false", st.relay2 ? "true" : "false",
           st.relay3 ? "true" : "false", st.sensorOk ? "true" : "false",
           st.heatingDisabled ? "true" : "false", st.overheat ? "true" : "false",
           st.wifiConnected ? "true" : "false", st.mqttConnected ? "true" : "false",
           safeSsid,
           WiFi.isConnected() ? WiFi.RSSI() : 0,
           WiFi.isConnected() ? ipText : "",
           safeMqttHost, mqttPort, (unsigned long)(lastMqttExchangeAt ? millis() - lastMqttExchangeAt : 0), safeWaterTargetC);
  SerialBT.print(message);
}

// Принимает команды CYD. Функция проверяет формат и помещает команду
// в очередь; затем processControlCommands() применяет её в основном loop().
void handleBluetoothCommand(char *command, const ControllerSnapshot &st) {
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
      return;
    }
    value = constrain(value, MIN_SETPOINT_C, MAX_SETPOINT_C);
    if (enqueueControlCommand(CMD_SET_WATER_TARGET, (float)value, true))
      SerialBT.printf("{\"type\":\"ack\",\"command\":\"SET_TARGET\",\"ok\":true,\"value\":%ld}\n", value);
    return;
  }

  if (cmd.startsWith("SET_ROOM_TARGET=")) {
    const char *valueText = cmd.c_str() + 16;
    char *endPtr = nullptr;
    float value = strtof(valueText, &endPtr);
    while (endPtr != nullptr && (*endPtr == ' ' || *endPtr == '\t' || *endPtr == '\r' || *endPtr == '\n')) endPtr++;
    if (endPtr == valueText || endPtr == nullptr || *endPtr != '\0' || !isfinite(value) ||
        value < ROOM_TARGET_MIN_C || value > ROOM_TARGET_MAX_C) {
      SerialBT.println("{\"type\":\"ack\",\"command\":\"SET_ROOM_TARGET\",\"ok\":false,\"error\":\"invalid_value\"}");
      return;
    }
    if (enqueueControlCommand(CMD_SET_ROOM_TARGET, value, false)) {
      SerialBT.printf("{\"type\":\"ack\",\"command\":\"SET_ROOM_TARGET\",\"ok\":true,\"value\":%.1f}\n", value);
    }
    return;
  }

  if (cmd.startsWith("ROOM_TEMP=")) {
    const char *valueText = cmd.c_str() + 10;
    char *endPtr = nullptr;
    float value = strtof(valueText, &endPtr);
    while (endPtr != nullptr && (*endPtr == ' ' || *endPtr == '\t' || *endPtr == '\r' || *endPtr == '\n')) endPtr++;
    if (endPtr == valueText || endPtr == nullptr || *endPtr != '\0' || !isfinite(value) || value < -40.0f || value > 85.0f) {
      LOG_ERROR("Bluetooth: некорректное значение ROOM_TEMP");
      return;
    }
    enqueueControlCommand(CMD_ROOM_TEMP_BT, value, false);
    return;
  }

  if (cmd.startsWith("SET_DISABLE=")) {
    String valueText = cmd.substring(12);
    valueText.trim(); valueText.toLowerCase();
    bool requestedDisable;
    if (valueText == "1" || valueText == "true" || valueText == "on") requestedDisable = true;
    else if (valueText == "0" || valueText == "false" || valueText == "off") requestedDisable = false;
    else {
      SerialBT.println("{\"type\":\"ack\",\"command\":\"SET_DISABLE\",\"ok\":false,\"error\":\"invalid_value\"}");
      return;
    }
    if (enqueueControlCommand(CMD_SET_HEATING_DISABLE, 0.0f, requestedDisable))
      SerialBT.printf("{\"type\":\"ack\",\"command\":\"SET_DISABLE\",\"ok\":true,\"value\":%s}\n", requestedDisable ? "true" : "false");
    return;
  }

  // SSID и пароль передаются в HEX, чтобы пробелы, запятые и символы
  // протокола не повреждали командную строку. Формат: CFG_WIFI=<ssidhex>,<passhex>.
  if (cmd.startsWith("CFG_WIFI=")) {
    String payload = cmd.substring(9);
    int comma = payload.indexOf(',');
    if (comma < 0) { SerialBT.println("{\"type\":\"ack\",\"command\":\"CFG_WIFI\",\"ok\":false}"); return; }
    String ssidHex = payload.substring(0, comma);
    String passHex = payload.substring(comma + 1);
    auto decodeHex = [](const String &hex, String &out) -> bool {
      if ((hex.length() & 1) || hex.length() > 128) return false;
      out = ""; out.reserve(hex.length() / 2);
      for (unsigned int i = 0; i < hex.length(); i += 2) {
        char pair[3] = {hex[i], hex[i + 1], 0};
        char *end = nullptr; long v = strtol(pair, &end, 16);
        if (end == pair || *end != 0 || v < 0 || v > 255) return false;
        out += (char)v;
      }
      return true;
    };
    String newSsid, newPassword;
    if (!decodeHex(ssidHex, newSsid) || !decodeHex(passHex, newPassword) ||
        newSsid.length() == 0 || newSsid.length() > 32 || newPassword.length() > 63) {
      SerialBT.println("{\"type\":\"ack\",\"command\":\"CFG_WIFI\",\"ok\":false,\"error\":\"invalid_value\"}"); return;
    }
    wifiSsid = newSsid; wifiPassword = newPassword;
    saveConfiguration(manualWaterTargetT);
    wifiConfigurationChanged = true;
    SerialBT.println("{\"type\":\"ack\",\"command\":\"CFG_WIFI\",\"ok\":true}");
    return;
  }

  // CFG_MQTT=<broker_hex>,<port>,<fallback_temp>. MQTT-логин/пароль
  // исходная версия проекта не использовала; в этой версии сохраняется
  // прежняя схема подключения без авторизации.
  if (cmd.startsWith("CFG_MQTT=")) {
    String payload = cmd.substring(9);
    int c1 = payload.indexOf(',');
    int c2 = c1 >= 0 ? payload.indexOf(',', c1 + 1) : -1;
    if (c1 < 0 || c2 < 0) { SerialBT.println("{\"type\":\"ack\",\"command\":\"CFG_MQTT\",\"ok\":false}"); return; }
    String hostHex = payload.substring(0, c1);
    long portValue = payload.substring(c1 + 1, c2).toInt();
    float safeValue = payload.substring(c2 + 1).toFloat();
    String newHost;
    bool hexOk = !(hostHex.length() & 1) && hostHex.length() <= 128;
    if (hexOk) {
      for (unsigned int i = 0; i < hostHex.length(); i += 2) {
        char pair[3] = {hostHex[i], hostHex[i + 1], 0}; char *ep = nullptr;
        long v = strtol(pair, &ep, 16);
        if (ep == pair || *ep != 0 || v < 0 || v > 255) { hexOk = false; break; }
        newHost += (char)v;
      }
    }
    if (!hexOk || newHost.length() > 63 ||
        portValue < 1 || portValue > 65535 || !isfinite(safeValue) || safeValue < 20.0f || safeValue > 60.0f) {
      SerialBT.println("{\"type\":\"ack\",\"command\":\"CFG_MQTT\",\"ok\":false,\"error\":\"invalid_value\"}"); return;
    }
    mqttHost = newHost; mqttPort = (uint16_t)portValue; safeWaterTargetC = safeValue;
    saveConfiguration(manualWaterTargetT);
    mqttConfigurationChanged = true;
    SerialBT.println("{\"type\":\"ack\",\"command\":\"CFG_MQTT\",\"ok\":true}");
    return;
  }

  if (cmd == "GET_CONFIG") {
    SerialBT.printf("{\"type\":\"config\",\"mqtt_host\":\"%s\",\"mqtt_port\":%u,\"safe_temp\":%.1f}\n",
                    mqttHost.c_str(), mqttPort, safeWaterTargetC);
    sendBluetoothStatus(st); return;
  }
  if (cmd == "GET_STATUS") { sendBluetoothStatus(st); return; }
  SerialBT.println("{\"type\":\"error\",\"error\":\"unknown_command\"}");
}

void maintainBluetooth(const ControllerSnapshot &st) {
  if (!bluetoothStarted) return;
  bool connectedNow = SerialBT.hasClient();
  if (connectedNow != bluetoothClientConnected) {
    bluetoothClientConnected = connectedNow;
    LOG_INFO(connectedNow ? "Bluetooth: пульт подключился" : "Bluetooth: пульт отключился");
    lastBluetoothStatusAt = 0;
  }

  while (SerialBT.available()) {
    char c = (char)SerialBT.read();
    if (c == '\n') {
      bluetoothRxLine[bluetoothRxLength] = '\0';
      handleBluetoothCommand(bluetoothRxLine, st);
      bluetoothRxLength = 0;
    } else if (c != '\r') {
      if (bluetoothRxLength < sizeof(bluetoothRxLine) - 1) bluetoothRxLine[bluetoothRxLength++] = c;
      else { bluetoothRxLength = 0; LOG_ERROR("Bluetooth: входящая команда слишком длинная"); }
    }
  }

  uint32_t now = millis();
  if (connectedNow && (uint32_t)(now - lastBluetoothStatusAt) >= BT_STATUS_PERIOD_MS) {
    lastBluetoothStatusAt = now;
    sendBluetoothStatus(st);
  }
}

// ============================================================================
// 10. MQTT
// ============================================================================

void mqttCallback(char *topic, byte *payload, unsigned int length) {
  lastMqttExchangeAt = millis();
  Serial.printf("[%10lu ms] [MQTT RX] topic=%s, length=%u\n", (unsigned long)millis(), topic, length);

  if (strcmp(topic, TOPIC_HEATING_DISABLE) == 0) {
    bool requestedDisable = false;
    if (parseBooleanPayload(payload, length, requestedDisable))
      enqueueControlCommand(CMD_SET_HEATING_DISABLE, 0.0f, requestedDisable);
    else LOG_ERROR("MQTT: некорректная команда heating/disable");
    return;
  }

  if (strcmp(topic, TOPIC_ROOM_SET_TEMP) == 0 || strcmp(topic, TOPIC_ROOM_CURRENT_TEMP) == 0) {
    if (length == 0 || length > 20) { LOG_ERROR("MQTT: некорректная длина температурного значения"); return; }
    char valueText[24]; memcpy(valueText, payload, length); valueText[length] = '\0';
    char *endPtr = nullptr; float value = strtof(valueText, &endPtr);
    if (endPtr == valueText || *endPtr != '\0' || !isfinite(value)) {
      LOG_ERROR("MQTT: некорректное числовое значение"); return;
    }
    if (strcmp(topic, TOPIC_ROOM_SET_TEMP) == 0) {
      if (value < ROOM_TARGET_MIN_C || value > ROOM_TARGET_MAX_C) { LOG_ERROR("MQTT: комнатная уставка вне диапазона 5...35 C"); return; }
      enqueueControlCommand(CMD_SET_ROOM_TARGET, value, false);
    } else {
      if (value < -40.0f || value > 85.0f) { LOG_ERROR("MQTT: комнатная температура вне диапазона"); return; }
      enqueueControlCommand(CMD_ROOM_TEMP_MQTT, value, false);
    }
  }
}

void subscribeMqttTopics(const ControllerSnapshot &st) {
  bool disableSubscribed = mqtt.subscribe(TOPIC_HEATING_DISABLE);
  bool roomTempSubscribed = mqtt.subscribe(TOPIC_ROOM_CURRENT_TEMP);
  bool roomTargetSubscribed = mqtt.subscribe(TOPIC_ROOM_SET_TEMP);
  Serial.printf("[MQTT] Подписки: heating/disable=%s, room/current=%s, room/set=%s\n",
                disableSubscribed ? "OK" : "FAIL", roomTempSubscribed ? "OK" : "FAIL",
                roomTargetSubscribed ? "OK" : "FAIL");
  char roomBuffer[16]; snprintf(roomBuffer, sizeof(roomBuffer), "%.1f", st.roomTarget);
  mqtt.publish(TOPIC_ROOM_SAVED_TEMP, roomBuffer, true);
}

void maintainMqttConnection(const ControllerSnapshot &st) {
  if (!WiFi.isConnected() || mqttHost.length() == 0 || mqtt.connected()) return;
  uint32_t now = millis();
  if ((uint32_t)(now - lastMqttAttemptAt) < MQTT_RETRY_PERIOD_MS) return;
  lastMqttAttemptAt = now;
  String clientId = "ESP32-Boiler-" + String((uint32_t)ESP.getEfuseMac(), HEX);
  Serial.printf("[%10lu ms] [MQTT] Подключение к %s:%u\n", (unsigned long)millis(), mqttHost.c_str(), mqttPort);
  if (mqtt.connect(clientId.c_str())) {
    lastMqttExchangeAt = millis();
    LOG_INFO("MQTT: соединение установлено");
    subscribeMqttTopics(st);
  } else {
    Serial.printf("[%10lu ms] [MQTT] Ошибка подключения, state=%d\n", (unsigned long)millis(), mqtt.state());
  }
}

void publishMqttData(const ControllerSnapshot &st) {
  if (!mqtt.connected()) return;
  char buffer[32];
  if (st.sensorOk) snprintf(buffer, sizeof(buffer), "%.1f", st.waterTemp);
  else snprintf(buffer, sizeof(buffer), "sensor_error");
  mqtt.publish(TOPIC_WATER_CURRENT_TEMP, buffer, true);
  snprintf(buffer, sizeof(buffer), "%d", st.waterTarget);
  mqtt.publish(TOPIC_WATER_SET_TEMP, buffer, true);
  snprintf(buffer, sizeof(buffer), "%.1f", st.roomTarget);
  mqtt.publish(TOPIC_ROOM_SAVED_TEMP, buffer, true);
  lastMqttExchangeAt = millis();
  if (st.roomTempValid) {
    snprintf(buffer, sizeof(buffer), "%.2f", st.roomTemp);
    mqtt.publish(TOPIC_ROOM_USED_TEMP, buffer, true);
  }
  mqtt.publish(TOPIC_CONTROL_MODE, st.automaticMode ? "AUTO" : "MANUAL", true);
  snprintf(buffer, sizeof(buffer), "%u", st.stages);
  mqtt.publish(TOPIC_HEATING_POWER, buffer, true);
  mqtt.publish(TOPIC_HEATING_DISABLE, st.heatingDisabled ? "1" : "0", true);
  mqtt.publish(TOPIC_STATUS, st.heatingDisabled ? "1" : "0", true);
  snprintf(buffer, sizeof(buffer), "%lu", (unsigned long)(millis() / 1000));
  mqtt.publish(TOPIC_UPTIME, buffer, true);
  if (WiFi.isConnected()) {
    String ip = WiFi.localIP().toString();
    mqtt.publish(TOPIC_IPADDR, ip.c_str(), true);
  }
}

void maintainNetworkServices(const ControllerSnapshot &snapshot) {
  // Сетевые службы вызываются из основного loop(), как в версии 4.7.
  // Отдельная задача NetworkServices и её стек не создаются.
  static uint32_t lastPublish = 0;

  maintainWiFi();
  wifiConnectedFlag = WiFi.isConnected();
  maintainOTA();

  // Новые параметры Wi-Fi, полученные от CYD, применяем в основном цикле.
  if (wifiConfigurationChanged) {
    wifiConfigurationChanged = false;
    LOG_INFO("Wi-Fi: применяю новые параметры, полученные от CYD");
    WiFi.disconnect(false, false);
    wifiConnectionStarted = false;
    lastWifiAttemptAt = 0;
    if (wifiSsid.length() > 0) {
      WiFi.begin(wifiSsid.c_str(), wifiPassword.c_str());
      wifiConnectionStarted = true;
      lastWifiAttemptAt = millis();
    }
  }

  // При изменении MQTT-брокера закрываем старое соединение и меняем сервер.
  if (mqttConfigurationChanged) {
    mqttConfigurationChanged = false;
    mqtt.disconnect();
    mqtt.setServer(mqttHost.c_str(), mqttPort);
    LOG_INFO("MQTT: новые параметры брокера применены");
  }

  if (wifiConnectedFlag) {
    if (mqtt.connected()) mqtt.loop();
    maintainMqttConnection(snapshot);
  }
  mqttConnectedFlag = mqtt.connected();

  const uint32_t now = millis();
  if ((uint32_t)(now - lastPublish) >= MQTT_PUBLISH_PERIOD_MS) {
    lastPublish = now;
    publishMqttData(snapshot);
  }
}

// ============================================================================
// 11. WI-FI
// ============================================================================

// Обработчик событий Wi-Fi: сообщает о подключении, потере связи и получении IP.
void onWiFiEvent(WiFiEvent_t event) {
  switch (event) {
    case ARDUINO_EVENT_WIFI_STA_CONNECTED:
      LOG_INFO("Wi-Fi STA: ассоциация с точкой доступа установлена");
      break;
    case ARDUINO_EVENT_WIFI_STA_GOT_IP:
      Serial.printf("[%10lu ms] [WIFI] Получен IP: %s, RSSI=%d dBm\n",
                    (unsigned long)millis(), WiFi.localIP().toString().c_str(), WiFi.RSSI());
      break;
    case ARDUINO_EVENT_WIFI_STA_DISCONNECTED:
      LOG_ERROR("Wi-Fi STA: соединение потеряно или подключение не удалось");
      break;
    default:
      break;
  }
}

// Только STA. Если сеть ещё не настроена, контроллер продолжает отопление,
// Bluetooth остаётся доступен, а параметры можно передать с экрана CYD.
void startStationConnection() {
  WiFi.setHostname(OTA_HOSTNAME);
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  if (wifiSsid.length() == 0) {
    LOG_INFO("Wi-Fi: SSID не настроен; ожидаю параметры от CYD по Bluetooth");
    wifiConnectionStarted = false;
    return;
  }
  Serial.printf("[WIFI] Подключение к сохранённой сети: %s\n", wifiSsid.c_str());
  WiFi.begin(wifiSsid.c_str(), wifiPassword.c_str());
  wifiConnectionStarted = true;
  lastWifiAttemptAt = millis();
}

void maintainWiFi() {
  if (wifiSsid.length() == 0) return;
  if (WiFi.isConnected()) return;

  const uint32_t now = millis();
  if (!wifiConnectionStarted) {
    WiFi.begin(wifiSsid.c_str(), wifiPassword.c_str());
    wifiConnectionStarted = true;
    lastWifiAttemptAt = now;
    LOG_INFO("Wi-Fi: первоначальный запрос подключения отправлен");
    return;
  }

  // Не вызываем WiFi.disconnect(): не обрываем текущую процедуру ассоциации.
  // Автоматическое переподключение включено; раз в 30 секунд лишь просим
  // драйвер повторить соединение, если сеть по-прежнему недоступна.
  if ((uint32_t)(now - lastWifiAttemptAt) >= WIFI_RETRY_PERIOD_MS) {
    lastWifiAttemptAt = now;
    LOG_INFO("Wi-Fi: запрос повторного подключения (без принудительного disconnect)");
    WiFi.reconnect();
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
  if (!WiFi.isConnected()) {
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
      otaSafetyLock = true;
      enqueueControlCommand(CMD_SET_HEATING_DISABLE, 0.0f, true);
    });

    ArduinoOTA.onEnd([]() {
      LOG_INFO("OTA: запись прошивки завершена; контроллер перезагрузится");
      otaSafetyLock = true;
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
      otaSafetyLock = true;
      enqueueControlCommand(CMD_SET_HEATING_DISABLE, 0.0f, true); // Блокировка до перезапуска.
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

  // OTA обслуживается из общего loop(), как и остальные сетевые службы.
  ArduinoOTA.handle();
}

// ============================================================================
// 12. КОМАНДЫ УПРАВЛЕНИЯ
// ============================================================================

void processControlCommands() {
  ControlCommand command;
  while (controlCommandQueue != nullptr && xQueueReceive(controlCommandQueue, &command, 0) == pdTRUE) {
    switch (command.type) {
      case CMD_SET_WATER_TARGET:
        setTargetTemperature((int)lroundf(command.value), command.flag);
        break;
      case CMD_SET_ROOM_TARGET:
        if (setRoomTargetTemperature(command.value, true))
          Serial.printf("[ROOM SETPOINT] Команда принята: %.1f C\n", roomTargetTemperature);
        break;
      case CMD_SET_HEATING_DISABLE:
        heatingDisabled = command.flag;
        if (heatingDisabled) allRelaysOff();
        Serial.printf("[HEATING DISABLE] %s\n", heatingDisabled ? "ON" : "OFF");
        break;
      case CMD_ROOM_TEMP_BT:
        if (remoteRoomTemperatureStale) {
          Serial.println("[ROOM TEMP BT] OK: получение комнатной температуры от CYD восстановлено");
          remoteRoomTemperatureStale = false;
        }
        remoteRoomTemperature = command.value;
        remoteRoomTemperatureValid = true;
        remoteRoomTemperatureAt = millis();
        remoteRoomTemperatureEverReceived = true;
        updateRoomTemperatureSource();
        Serial.printf("[%10lu ms] [ROOM TEMP BT] Получено от CYD: %.2f C\n",
                      (unsigned long)remoteRoomTemperatureAt, remoteRoomTemperature);
        break;
      case CMD_ROOM_TEMP_MQTT:
        mqttRoomTemperature = command.value;
        mqttRoomTemperatureValid = true;
        mqttRoomTemperatureAt = millis();
        updateRoomTemperatureSource();
        Serial.printf("[ROOM TEMP MQTT] %.2f C\n", mqttRoomTemperature);
        break;
    }
  }
}

void publishControllerSnapshot() {
  // В однопоточной архитектуре снимок хранится в обычной структуре RAM.
  // FreeRTOS-очереди снимков не нужны: Bluetooth и MQTT вызываются из loop().
  ControllerSnapshot &st = controllerSnapshot;
  st = {};
  st.waterTemp = tempC;
  st.roomTemp = controlRoomTemperature;
  st.roomTarget = roomTargetTemperature;
  st.waterTrend = waterTrendCPerMin;
  st.waterTarget = targetT;
  st.manualWaterTarget = manualWaterTargetT;
  st.stages = powerStages;
  st.sensorOk = sensorOk;
  st.roomTempValid = controlRoomTemperatureValid;
  st.trendValid = waterTrendValid;
  st.automaticMode = automaticMode;
  st.heatingDisabled = heatingDisabled;
  st.overheat = overheatLatched;
  st.relay1 = relay1State; st.relay2 = relay2State; st.relay3 = relay3State;
  st.wifiConnected = wifiConnectedFlag;
  st.mqttConnected = mqttConnectedFlag;
  strncpy(st.roomSource, controlRoomSource.c_str(), sizeof(st.roomSource) - 1);
}

// Контроль актуальности комнатной температуры от CYD.
// Диагностическая функция: сама по себе не меняет режим, PID или реле.
// Решение о переходе AUTO/MANUAL при потере всех источников принимает updateRoomPID().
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

  // Пользовательские задачи FreeRTOS не создаются. Bluetooth запускается ниже
  // напрямую, а обслуживание всех подсистем выполняется из основного loop().

  // ЭТАП 3. Настраиваем входы энкодера.
  LOG_INFO("SETUP 3: настройка входов энкодера");
  pinMode(PIN_ENC_S1, INPUT_PULLUP);                    // Вход фазы S1; подтяжка удерживает HIGH в покое.
  pinMode(PIN_ENC_S2, INPUT_PULLUP);                    // Вход фазы S2; подтяжка удерживает HIGH в покое.
  pinMode(PIN_ENC_KEY, INPUT_PULLUP);                   // Вход KEY; LOW означает нажатие.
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
  LOG_INFO("SETUP 5: Preferences загружены; NVS обслуживается из основного loop()");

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
  mqtt.setSocketTimeout(1);                            // В общем loop() ограничиваем сетевое ожидание одной секундой.
  mqtt.setKeepAlive(15);                               // Более частое обнаружение потери брокера.
  LOG_INFO("SETUP 7: MQTT-клиент настроен");

  // ЭТАП 9. Подписываемся на события Wi-Fi до начала подключения.
  WiFi.onEvent(onWiFiEvent);                            // Получаем события подключения и отключения.
  LOG_INFO("SETUP 9: обработчик событий Wi-Fi зарегистрирован");

  // Wi-Fi запускается после настройки MQTT и очереди команд.

  // ЭТАП 11. Создаём небольшую очередь команд.
  // Она нужна для единообразной передачи команд от Bluetooth, MQTT и OTA
  // в обработчик управления; отдельных задач и очередей снимков нет.
  controlCommandQueue = xQueueCreate(16, sizeof(ControlCommand));
  if (controlCommandQueue == nullptr) {
    LOG_ERROR("FreeRTOS: не удалось создать очередь команд; нагрев остаётся выключенным");
    allRelaysOff();
    while (true) delay(1000);
  }

  drawDisplay();
  publishControllerSnapshot();

  // В отличие от v4.8/v4.9.2, пользовательские задачи FreeRTOS не создаём.
  // Управление, Bluetooth и сеть обслуживаются из loop(), как в v4.7.
  // Это исключает выделение двух дополнительных стеков по 8192 байта.
  Serial.printf("[MEM] До запуска Bluetooth: free heap=%u, largest block=%u\n",
                ESP.getFreeHeap(), heap_caps_get_largest_free_block(MALLOC_CAP_8BIT));

  // Bluetooth Classic SPP запускается прямо из setup(); команды и телеметрия
  // обрабатываются в loop(). Это соответствует проверенной схеме v4.7.
  startBluetooth();

  // Только Wi-Fi STA. Если SSID ещё не настроен, ожидаем CFG_WIFI от CYD.
  LOG_INFO("SETUP: запуск Wi-Fi STA (без AP и HTTP; конфигурация через CYD)");
  startStationConnection();

  publishControllerSnapshot();
  Serial.printf("[MEM] После запуска Bluetooth/Wi-Fi: free heap=%u, largest block=%u\n",
                ESP.getFreeHeap(), heap_caps_get_largest_free_block(MALLOC_CAP_8BIT));
  Serial.printf("[SETUP COMPLETE] Bluetooth=%s; управление и сеть работают из loop()\n",
                bluetoothStarted ? "OK" : "FAIL");
}

// ============================================================================
// 15. ОСНОВНОЙ ЦИКЛ — АРХИТЕКТУРА V4.7
// ============================================================================

void loop() {
  // Весь код выполняется последовательно в основном loopTask Arduino.
  // Отдельных HeatingControl и NetworkServices задач нет.
  // Поэтому важно сначала выполнять датчик и управление, а уже затем сеть.
  static uint32_t lastControlAt = 0;
  static uint32_t lastDisplayAt = 0;
  static uint32_t lastHeapReportAt = 0;
  uint32_t now = millis();

  // 1. Применяем команды, полученные по Bluetooth или MQTT в предыдущем цикле.
  processControlCommands();

  // 2. Часто опрашиваем энкодер и неблокирующий DS18B20.
  processEncoder();
  processTemperatureSensor();
  checkRemoteRoomTemperatureFreshness();

  // 3. Управление PID и ступенями выполняется с исходным периодом 1 секунда.
  //    Все аварийные условия проверяются внутри controlHeating().
  if ((uint32_t)(now - lastControlAt) >= CONTROL_PERIOD_MS) {
    lastControlAt = now;
    updateRoomPID();
    controlHeating();
  }

  // 4. Обновляем OLED и диагностический статус.
  if ((uint32_t)(now - lastDisplayAt) >= DISPLAY_PERIOD_MS) {
    lastDisplayAt = now;
    drawDisplay();

    Serial.printf("[STATUS v%s] Temp: ", FIRMWARE_VERSION);
    if (sensorOk) Serial.print(tempC, 1); else Serial.print("ERROR");
    Serial.print(" C | Target: "); Serial.print(targetT);
    Serial.print(" C | Mode: "); Serial.print(automaticMode ? "AUTO" : "MANUAL");
    Serial.print(" | ManualTarget: "); Serial.print(manualWaterTargetT);
    Serial.print(" C | RoomTarget: "); Serial.print(roomTargetTemperature, 1);
    Serial.print(" C | Disable: "); Serial.print(heatingDisabled);
    Serial.print(" | Power: "); Serial.print(powerStages);
    Serial.print(" (kW="); Serial.print(powerStages * 2);
    Serial.print(") | Trend: ");
    if (waterTrendValid) Serial.print(waterTrendCPerMin, 3); else Serial.print("WAIT");
    Serial.print(" C/min | Overheat: "); Serial.println(overheatLatched);
  }

  // 5. Формируем единый снимок состояния для Bluetooth и MQTT.
  //    В отличие от многозадачной версии, снимок хранится напрямую в RAM.
  wifiConnectedFlag = WiFi.isConnected();
  mqttConnectedFlag = mqtt.connected();
  publishControllerSnapshot();

  maintainBluetooth(controllerSnapshot);
  maintainNetworkServices(controllerSnapshot);

  // Сохраняем актуальные флаги сети в следующем снимке.
  wifiConnectedFlag = WiFi.isConnected();
  mqttConnectedFlag = mqtt.connected();
  publishControllerSnapshot();

  // 6. Периодически контролируем память. Это позволит увидеть, растёт ли
  //    потребление heap после запуска Wi-Fi, MQTT и Bluetooth.
  if ((uint32_t)(now - lastHeapReportAt) >= 30000) {
    lastHeapReportAt = now;
    Serial.printf("[MEM] free=%u, min_free=%u, largest_block=%u\n",
                  ESP.getFreeHeap(), ESP.getMinFreeHeap(),
                  heap_caps_get_largest_free_block(MALLOC_CAP_8BIT));
  }

  // Небольшая уступка системным задачам ESP32, как в версии 4.7.
  delay(2);
}
