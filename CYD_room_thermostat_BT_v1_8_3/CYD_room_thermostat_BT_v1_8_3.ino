/*
  CYD_room_thermostat_BT_v1.8.3.ino — ОБНОВЛЕНИЕ ЭКРАНА ПО ИЗМЕНЕНИЮ
  --------------------------------------------------------------------

  ИЗМЕНЕНИЯ ВЕРСИИ 1.8.3 (14.12.2026):
    - Уменьшен шрифт температуры BOILER WATER в динамической отрисовке
      до размера, совпадающего с первоначальной отрисовкой панели.
      Значение больше не заходит на область TARGET.
    - Основной экран больше не перерисовывается по таймеру.
      Каждое динамическое поле обновляется только при изменении
      отображаемого значения или состояния.
    - При нажатии кнопок комнатной уставки обновляется только её поле;
      вся панель не перерисовывается.
    - Статические элементы интерфейса и сенсорные зоны сохранены.

  ИЗМЕНЕНИЯ ВЕРСИИ 1.8.2 (14.12.2026):
    - Буфер входящей JSON-телеметрии увеличен с 384 до 1024 байт.
      Это позволяет принимать полный пакет статуса котла v4.9.3,
      который формируется в буфере размером 640 байт.
    - Добавлен режим отбрасывания повреждённой/слишком длинной строки
      до ближайшего LF. Хвост переполненного JSON больше не передаётся
      парсеру как будто это самостоятельный пакет.
    - При новом Bluetooth-подключении сбрасывается незавершённая
      строка от предыдущего соединения.
    - Интерфейс, геометрия, цвета, шрифты, сенсорные зоны, Wi-Fi scan,
      фоновые задачи и протокол команд сохранены без изменений.

  ИЗМЕНЕНИЯ ВЕРСИИ 1.8.1 (14.12.2026):
    - Подключение Bluetooth Classic вынесено в отдельную задачу FreeRTOS.
      Тайм-аут SerialBT.connect() больше не блокирует основной loop() и
      не останавливает сенсор, датчик и обновление дисплея.
    - Все обращения к объекту SerialBT синхронизированы mutex, чтобы
      задача подключения и основной цикл не обращались к SPP одновременно.
    - Повторные попытки подключения выполняются независимо с интервалом.
    - Сканирование Wi-Fi также вынесено в отдельную задачу; экран
      продолжает обслуживаться во время поиска сетей.
    - Результаты сканирования передаются основному циклу для отрисовки.
    - Сохранены протокол котла v4.9, датчик GPIO27 и вся логика настроек.
    - Геометрия, цвета, размеры, шрифты, ориентация и сенсорные зоны UI
      не изменялись.

  ИЗМЕНЕНИЯ ВЕРСИИ 1.8:
    - Добавлен ярлык-шестерёнка в верхнюю строку основного экрана; открывает
      экран сетевых настроек. Существующие элементы основного экрана, их
      координаты, размеры, цвета и шрифты сохранены.
    - Добавлены страницы сетевых настроек и статуса; верхний значок со
      стрелками переключает эти две страницы. Касание слева в заголовке
      возвращает на основной экран.
    - CYD сканирует доступные Wi-Fi сети, позволяет выбрать SSID и ввести
      пароль, адрес MQTT-брокера, порт и резервную температуру PID.
    - Настройки отправляются основному контроллеру по Bluetooth SPP и
      сохраняются в его NVS. Значение резервной температуры по умолчанию 40 C.
    - Добавлен экран состояния Wi-Fi, RSSI, IP, MQTT, Bluetooth и времени
      последнего обмена с MQTT.
    - Сохранены ориентация TFT 1, touch 3 и отключённая инверсия цветов.

  ИЗМЕНЕНИЯ ВЕРСИИ 1.7:
    - Комнатная уставка передаётся основному контроллеру командой
      SET_ROOM_TARGET=<значение> после нажатия кнопок «−» или «+».
    - Пульт принимает room_target_temp из телеметрии котла; сохранённая
      в NVS контроллера уставка восстанавливается на экране при подключении.
    - Основное значение комнатной уставки хранится в контроллере котла,
      а не в локальной памяти CYD.
    - Все координаты, размеры, цвета, шрифты, ориентация, сенсорные зоны
      и прочие настройки интерфейса оставлены без изменений.

  ИЗМЕНЕНИЯ ВЕРСИИ 1.6:
    - Обновлена версия совместимости с основным контроллером v4.3.
    - Передача ROOM_TEMP по-прежнему выполняется раз в секунду при
      исправном датчике и активном Bluetooth; это обеспечивает контроль
      свежести данных на стороне котла.
    - Код обмена, датчик, сенсорное управление и весь интерфейс сохранены.

  ИЗМЕНЕНИЯ ВЕРСИИ 1.5:
    - Добавлена передача текущей комнатной температуры на контроллер котла
      по Bluetooth Classic SPP командой ROOM_TEMP=<температура>.
    - Передача выполняется раз в секунду только при корректном показании
      локального DS18B20 и активном Bluetooth-соединении.
    - При ошибке датчика передача температуры прекращается.
    - Геометрия, цвета, размеры, шрифты, ориентация и настройки интерфейса
      полностью сохранены без изменений.
    - Приём телеметрии котла и существующее сенсорное управление сохранены.

  Назначение этой версии:
    - Отрисовка интерфейса комнатного термостата на CYD 2.8".
    - Сенсорное изменение заданной температуры комнаты кнопками «−» и «+».
    - Передача комнатной уставки основному контроллеру с сохранением в NVS котла.
    - Отображение температуры комнаты и теплоносителя.
    - Отображение трёх ступеней нагрева.
    - Подключение к контроллеру котла по Bluetooth Classic SPP.
    - Чтение комнатного DS18B20 на GPIO27.
    - Приём температуры воды, уставки воды и ступеней нагрева от котла.
    - Отображение состояния Bluetooth в верхней строке.
    - Общий индикатор состояния: зелёный — ошибок нет, красный — ошибка.

  ИНТЕРФЕЙС: исходные элементы, их геометрия, цвета и сенсорные зоны
  сохранены; единственное дополнение основного экрана — ярлык-шестерёнка.
  Дата: 14.12.2026
  Сохранены ориентация TFT 1, touch 3 и отключённая инверсия цветов.

  ВАЖНО:
    - Комнатная температура берётся с локального DS18B20 на GPIO27 CYD.
    - Температура воды и ступени нагрева принимаются от Boiler_Thermostat.
    - Основной контроллер использует прошивку v4.9.
    - Комнатная уставка хранится в NVS основного контроллера и синхронизируется
      с пультом при подключении и после изменения кнопками.
    - Этот скетч не управляет реле котла.

  Плата:
    ESP32-2432S028 (CYD), дисплей 2.8", 240x320, XPT2046.

  Проверенная конфигурация именно этой платы:
    Драйвер дисплея: ST7789
    Инициализация:   tft.init(240, 320)
    Ориентация TFT:  tft.setRotation(1)       // 320x240
    Инверсия цветов: tft.invertDisplay(false) // цвета отображаются верно
    Ориентация touch: touch.setRotation(3)

  Выводы TFT:
    MOSI = GPIO13
    MISO = GPIO12
    SCLK = GPIO14
    CS   = GPIO15
    DC   = GPIO2
    BL   = GPIO21
    RESET дисплея отдельным выводом не управляется.

  Выводы сенсорного контроллера XPT2046:
    CLK  = GPIO25
    MOSI = GPIO32
    MISO = GPIO39
    CS   = GPIO33
    IRQ  = GPIO36

  Библиотеки Arduino IDE:
    1. Adafruit GFX Library
    2. Adafruit ST7735 and ST7789 Library
    3. XPT2046_Touchscreen by Paul Stoffregen
    4. OneWire
    5. DallasTemperature
    BluetoothSerial входит в пакет ESP32 Arduino Core.

  ВАЖНО ПО БЕЗОПАСНОСТИ:
    Этот скетч управляет только экраном CYD. Он не управляет реле котла.
    Не подключайте к GPIO ESP32 сигналы напряжением 5 В.

  КАЛИБРОВКА СЕНСОРА:
    Для координат касания сохранён принцип из проверенного тестового
    скетча: диапазон raw X/Y 200...3900 масштабируется на размер экрана.
    Это предварительная линейная калибровка. Если нажатия попадают мимо
    кнопок, позже уточним четыре крайних значения по фактическим замерам.
*/

// ====================================================================
// 1. БИБЛИОТЕКИ
// ====================================================================

#include <SPI.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ST7789.h>
#include <XPT2046_Touchscreen.h>
#include <OneWire.h>
#include <DallasTemperature.h>
#include <math.h>
#include <stdlib.h>
#include <BluetoothSerial.h>
#include <WiFi.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <freertos/semphr.h>

// ====================================================================
// 2. РАСПИНОВКА CYD ESP32-2432S028
// ====================================================================

// Дисплей ST7789 использует основной аппаратный SPI.
static const int TFT_SCLK_PIN = 14;
static const int TFT_MISO_PIN = 12;
static const int TFT_MOSI_PIN = 13;
static const int TFT_CS_PIN   = 15;
static const int TFT_DC_PIN   = 2;
static const int TFT_BL_PIN   = 21;

// Сенсор XPT2046 использует отдельный SPI-контроллер HSPI.
static const int TOUCH_SCLK_PIN = 25;
static const int TOUCH_MISO_PIN = 39;
static const int TOUCH_MOSI_PIN = 32;
static const int TOUCH_CS_PIN   = 33;
static const int TOUCH_IRQ_PIN  = 36;

// ====================================================================
// 3. ОБЪЕКТЫ ДИСПЛЕЯ И СЕНСОРА
// ====================================================================

// RESET=-1: отдельный GPIO сброса дисплея не используется.
Adafruit_ST7789 tft(TFT_CS_PIN, TFT_DC_PIN, -1);

// Для сенсора создаём отдельный SPI-интерфейс, чтобы не смешивать
// его линии с линиями дисплея.
SPIClass touchSPI(HSPI);
XPT2046_Touchscreen touch(TOUCH_CS_PIN, TOUCH_IRQ_PIN);

// Комнатный DS18B20 подключён к CH1 платы CYD (GPIO27).
static const uint8_t ROOM_SENSOR_PIN = 27;
OneWire roomOneWire(ROOM_SENSOR_PIN);
DallasTemperature roomSensor(&roomOneWire);

// CYD работает Bluetooth-клиентом и подключается к SPP-серверу котла.
BluetoothSerial SerialBT;
static const char *BT_SERVER_NAME = "Boiler_Thermostat";
static const char *BT_PAIR_PIN = "2468";

// ====================================================================
// 4. ЦВЕТОВАЯ ПАЛИТРА RGB565
// ====================================================================

// Используем стандартные значения RGB565.
// Инверсия дисплея отключена отдельно командой tft.invertDisplay(false).
#define C_BLACK       0x0000
#define C_WHITE       0xFFFF
#define C_RED         0xF800
#define C_GREEN       0x07E0
#define C_BLUE        0x001F
#define C_YELLOW      0xFFE0
#define C_CYAN        0x07FF
#define C_MAGENTA     0xF81F
#define C_DARK        0x2104
#define C_TEXT        0x18E3
#define C_MUTED       0x7BEF
#define C_BACKGROUND  0xEF7D
#define C_PANEL       0xFFFF
#define C_BORDER      0xC618
#define C_ACCENT      0x05E0
#define C_ACCENT_DARK 0x03E0
#define C_ERROR       0xF800
#define C_VALUE       0xF800
#define C_STAGE_ON    0x07E0
#define C_STAGE_OFF   0xD69A

// ====================================================================
// 5. НАСТРОЙКИ И ДАННЫЕ ИНТЕРФЕЙСА
// ====================================================================

// Реальные измерения. NAN означает, что корректного значения пока нет.
float roomTemperature = NAN;       // Локальный DS18B20 CYD, GPIO27.
float boilerTemperature = NAN;      // Получаем по Bluetooth от основного ESP32.
float boilerTarget = NAN;           // Текущая уставка теплоносителя из контроллера.

// Отображаемая комнатная уставка; сохранённое значение приходит от котла.
float roomTarget = 22.0f;

// Состояния трёх ступеней нагрева от контроллера котла.
bool heatingStage[3] = { false, false, false };

volatile bool bluetoothConnected = false;
bool pendingRoomTargetSend = false;
bool roomSensorOk = false;
bool boilerSensorOk = false;
bool boilerOverheat = false;
bool heatingDisabled = false;
bool systemError = true;

// Время последнего корректного пакета телеметрии от котла.
uint32_t lastBoilerPacketAt = 0;
const uint32_t BT_DATA_TIMEOUT_MS = 3500;

// Приём JSON построчно: контроллер отправляет один JSON-объект с LF.
// В котле v4.9.3 исходный буфер телеметрии равен 640 байтам;
// здесь оставлен запас, чтобы принять строку целиком вместе с LF/CR.
char bluetoothRxLine[1024];
uint16_t bluetoothRxLength = 0;
// true означает, что текущая строка переполнена и её остаток нужно
// игнорировать до символа LF, не передавая частичный JSON парсеру.
bool bluetoothRxDiscarding = false;
uint32_t lastBluetoothAttemptAt = 0;
const uint32_t BLUETOOTH_RETRY_MS = 7000;

// Неблокирующее преобразование локального DS18B20.
bool roomConversionPending = false;
uint32_t roomConversionStartedAt = 0;
uint32_t roomLastRequestAt = 0;
const uint32_t ROOM_CONVERSION_MS = 800;
const uint32_t ROOM_REQUEST_MS = 1000;

// Ограничения уставки комнаты.
const float ROOM_TARGET_MIN = 5.0f;
const float ROOM_TARGET_MAX = 35.0f;
const float ROOM_TARGET_STEP = 0.5f;

// Сетевые параметры редактируются на CYD, но хранятся в NVS основного котла.
String selectedWifiSsid = "";
String wifiPasswordInput = "";
String mqttHostInput = "";
uint16_t mqttPortInput = 1883;
float safeTemperatureInput = 40.0f;

bool wifiConnectedRemote = false;
bool mqttConnectedRemote = false;
int wifiRssiRemote = 0;
String wifiIpRemote = "";
String mqttHostRemote = "";
String wifiSsidRemote = "";
bool settingsDirty = false;
bool wifiSettingsDirty = false;
uint16_t mqttPortRemote = 1883;
uint32_t mqttLastExchangeMs = 0;
float safeTemperatureRemote = 40.0f;

String scannedSsid[5];
int scannedRssi[5] = {0, 0, 0, 0, 0};
uint8_t scannedCount = 0;
bool scanInProgress = false;
volatile bool scanFinished = false;
volatile int scanTaskResult = 0;
TaskHandle_t bluetoothTaskHandle = nullptr;
TaskHandle_t wifiScanTaskHandle = nullptr;
SemaphoreHandle_t bluetoothMutex = nullptr;

// Экран 0 — исходный термостат; 1 — настройки; 2 — сетевой статус.
enum UiPage : uint8_t { PAGE_MAIN = 0, PAGE_SETTINGS = 1, PAGE_NETWORK_STATUS = 2 };
UiPage currentPage = PAGE_MAIN;

enum KeyboardTarget : uint8_t { KEYBOARD_NONE = 0, KEYBOARD_WIFI_PASSWORD, KEYBOARD_MQTT_HOST, KEYBOARD_MQTT_PORT };
KeyboardTarget keyboardTarget = KEYBOARD_NONE;
String keyboardBuffer = "";
uint8_t keyboardMode = 0; // 0=верхний регистр, 1=нижний, 2=символы.


// ====================================================================
// 6. РАЗМЕРЫ ЭКРАНА И РАСПОЛОЖЕНИЕ ЭЛЕМЕНТОВ
// ====================================================================

// При tft.setRotation(1) активная область должна быть 320x240.
const int16_t SCREEN_W = 320;
const int16_t SCREEN_H = 240;

// Верхняя строка.
const int16_t HEADER_H = 34;

// Верхняя карточка температуры комнаты.
const int16_t ROOM_X = 8;
const int16_t ROOM_Y = 42;
const int16_t ROOM_W = 304;
const int16_t ROOM_H = 112;

// Нижняя карточка температуры котла.
const int16_t BOILER_X = 8;
const int16_t BOILER_Y = 162;
const int16_t BOILER_W = 304;
const int16_t BOILER_H = 70;

// Кнопки изменения комнатной уставки.
const int16_t BTN_MINUS_X = 200;
const int16_t BTN_PLUS_X  = 256;
const int16_t BTN_Y       = 104;
const int16_t BTN_W       = 48;
const int16_t BTN_H       = 38;

// ====================================================================
// 7. ПЕРЕМЕННЫЕ ОБРАБОТКИ КАСАНИЙ И ОБНОВЛЕНИЯ ЭКРАНА
// ====================================================================

// Время последнего принятого касания.
// Нужна небольшая пауза, чтобы одно нажатие не меняло уставку
// много раз подряд.
uint32_t lastTouchAt = 0;
const uint32_t TOUCH_DEBOUNCE_MS = 220;

// Флаг предыдущего состояния касания.
// Используется для обработки одного события на одно нажатие.
bool touchWasDown = false;

// Период обновления вспомогательной страницы сетевого статуса.
// Главный экран обновляется по фактическому изменению данных, без таймера.
uint32_t lastScreenUpdateAt = 0;
const uint32_t SCREEN_UPDATE_MS = 500;

// Кэш того, что уже выведено на главный экран.
// Сравниваем именно отображаемые строки с точностью до 0.1 C:
// изменения сотых долей градуса не вызывают лишнюю перерисовку.
char shownRoomTemperature[16] = "\x01";
char shownRoomTarget[16] = "\x01";
char shownBoilerTemperature[16] = "\x01";
char shownBoilerTarget[24] = "\x01";
int8_t shownHeatingStage[3] = { -1, -1, -1 };
int8_t shownBluetoothState = -1;
int8_t shownSystemState = -1;

// ====================================================================
// 8. BLUETOOTH И ЛОКАЛЬНЫЙ DS18B20
// ====================================================================

// Период передачи комнатной температуры на основной контроллер.
const uint32_t ROOM_TEMP_SEND_PERIOD_MS = 1000;
uint32_t lastRoomTempSentAt = 0;

// Извлекает числовое поле из простой JSON-строки. Для текущей телеметрии
// контроллера достаточно поиска имени поля и преобразования strtof().
bool jsonReadFloat(const char *json, const char *key, float &value) {
  char pattern[40];
  snprintf(pattern, sizeof(pattern), "\"%s\":", key);
  const char *p = strstr(json, pattern);
  if (!p) return false;
  p += strlen(pattern);
  while (*p == ' ' || *p == '\t') p++;
  if (strncmp(p, "null", 4) == 0) return false;
  char *endPtr = nullptr;
  float parsed = strtof(p, &endPtr);
  if (endPtr == p || !isfinite(parsed)) return false;
  value = parsed;
  return true;
}

bool jsonReadBool(const char *json, const char *key, bool &value) {
  char pattern[40];
  snprintf(pattern, sizeof(pattern), "\"%s\":", key);
  const char *p = strstr(json, pattern);
  if (!p) return false;
  p += strlen(pattern);
  while (*p == ' ' || *p == '\t') p++;
  if (strncmp(p, "true", 4) == 0) { value = true; return true; }
  if (strncmp(p, "false", 5) == 0) { value = false; return true; }
  return false;
}

bool jsonReadString(const char *json, const char *key, String &value) {
  char pattern[40];
  snprintf(pattern, sizeof(pattern), "\"%s\":\"", key);
  const char *p = strstr(json, pattern);
  if (!p) return false;
  p += strlen(pattern);
  const char *end = strchr(p, '"');
  if (!end) return false;
  value = "";
  while (p < end) value += *p++;
  return true;
}

// Обрабатывает телеметрию, которую отправляет штатная прошивка котла v4.x.
void processBoilerJson(const char *json) {
  if (strstr(json, "\"type\":\"status\"") == nullptr) return;

  float value;
  bool flag;

  boilerSensorOk = jsonReadFloat(json, "water_temp", value);
  if (boilerSensorOk) boilerTemperature = value;

  if (jsonReadFloat(json, "target_water_temp", value)) boilerTarget = value;

  // Получаем комнатную уставку из основного контроллера.
  // Обновляем локальную переменную только при корректном значении в диапазоне.
  if (jsonReadFloat(json, "room_target_temp", value) &&
      value >= ROOM_TARGET_MIN && value <= ROOM_TARGET_MAX &&
      fabsf(value - roomTarget) >= 0.05f) {
    roomTarget = value;
    Serial.printf("[BT RX] Комнатная уставка из котла: %.1f C\n", roomTarget);
  }

  if (jsonReadBool(json, "relay1", flag)) heatingStage[0] = flag;
  if (jsonReadBool(json, "relay2", flag)) heatingStage[1] = flag;
  if (jsonReadBool(json, "relay3", flag)) heatingStage[2] = flag;
  if (jsonReadBool(json, "overheat", flag)) boilerOverheat = flag;
  if (jsonReadBool(json, "heating_disabled", flag)) heatingDisabled = flag;
  if (jsonReadBool(json, "wifi_connected", flag)) wifiConnectedRemote = flag;
  if (jsonReadBool(json, "mqtt_connected", flag)) mqttConnectedRemote = flag;
  if (jsonReadFloat(json, "wifi_rssi", value)) wifiRssiRemote = (int)value;
  if (jsonReadFloat(json, "mqtt_port", value)) mqttPortRemote = (uint16_t)value;
  if (jsonReadFloat(json, "mqtt_last_ms", value)) mqttLastExchangeMs = (uint32_t)value;
  if (jsonReadFloat(json, "safe_temp", value)) safeTemperatureRemote = value;
  jsonReadString(json, "wifi_ip", wifiIpRemote);
  jsonReadString(json, "wifi_ssid", wifiSsidRemote);
  jsonReadString(json, "mqtt_host", mqttHostRemote);
  if (!settingsDirty) {
    selectedWifiSsid = wifiSsidRemote;
    mqttHostInput = mqttHostRemote;
    mqttPortInput = mqttPortRemote;
    safeTemperatureInput = safeTemperatureRemote;
  }

  lastBoilerPacketAt = millis();
  Serial.printf("[BT RX] Вода: ");
  if (boilerSensorOk) Serial.printf("%.1f C", boilerTemperature);
  else Serial.print("ошибка датчика котла");
  Serial.printf("; уставка воды: %.1f C; ступени: %u\n",
                boilerTarget,
                (unsigned)heatingStage[0] + (unsigned)heatingStage[1] + (unsigned)heatingStage[2]);
}

// Отдельная задача Bluetooth. Вызов connect() может ждать до тайм-аута
// библиотеки, поэтому он не должен выполняться в основном loop().
// Mutex исключает одновременное обращение к SerialBT из двух задач.
void bluetoothConnectionTask(void *parameter) {
  (void)parameter;
  bool wasConnected = false;
  uint32_t lastAttempt = millis() - BLUETOOTH_RETRY_MS;

  for (;;) {
    if (bluetoothMutex && xSemaphoreTake(bluetoothMutex, portMAX_DELAY) == pdTRUE) {
      bool connectedNow = SerialBT.connected();

      if (connectedNow) {
        if (!wasConnected) {
          // Новое соединение — начинаем приём с чистой строки.
          bluetoothRxLength = 0;
          bluetoothRxDiscarding = false;
          bluetoothConnected = true;
          Serial.println("[BT] Соединение с Boiler_Thermostat установлено");
          SerialBT.println("GET_CONFIG");
          SerialBT.println("GET_STATUS");
        }
        wasConnected = true;
        bluetoothConnected = true;
      } else {
        if (wasConnected) {
          Serial.println("[BT] Соединение с котлом потеряно");
        }
        wasConnected = false;
        bluetoothConnected = false;

        uint32_t now = millis();
        if ((uint32_t)(now - lastAttempt) >= BLUETOOTH_RETRY_MS) {
          lastAttempt = now;
          Serial.println("[BT] Фоновая попытка подключения к Boiler_Thermostat...");
          // Эта операция может блокировать только данную задачу,
          // но не интерфейс, touch или опрос комнатного датчика.
          BTStatus result = SerialBT.connect(String(BT_SERVER_NAME));
          if (result == BTStatus::OK) {
            // Подключение только что установлено: очищаем старый фрагмент.
            bluetoothRxLength = 0;
            bluetoothRxDiscarding = false;
            wasConnected = true;
            bluetoothConnected = true;
            Serial.println("[BT] Подключение выполнено");
            SerialBT.println("GET_CONFIG");
            SerialBT.println("GET_STATUS");
          } else {
            Serial.printf("[BT] Подключение не выполнено, код=%d\n", (int)result);
          }
        }
      }
      xSemaphoreGive(bluetoothMutex);
    }
    vTaskDelay(pdMS_TO_TICKS(100));
  }
}

// Читает входящий поток SPP. Если задача подключения сейчас заняла mutex,
// чтение просто откладывается до следующего прохода loop(), без ожидания.
// Переполненная строка полностью отбрасывается до LF: её хвост нельзя
// передавать JSON-парсеру как отдельный корректный пакет.
void processBluetoothInput() {
  if (!bluetoothConnected || !bluetoothMutex) return;
  if (xSemaphoreTake(bluetoothMutex, 0) != pdTRUE) return;

  while (SerialBT.available()) {
    char c = (char)SerialBT.read();

    if (c == '\n') {
      if (!bluetoothRxDiscarding) {
        bluetoothRxLine[bluetoothRxLength] = '\0';
        if (bluetoothRxLength > 0) {
          processBoilerJson(bluetoothRxLine);
        }
      }

      // LF завершает как корректную, так и отброшенную строку.
      bluetoothRxLength = 0;
      bluetoothRxDiscarding = false;
      continue;
    }

    if (c == '\r' || bluetoothRxDiscarding) {
      continue;
    }

    if (bluetoothRxLength < sizeof(bluetoothRxLine) - 1) {
      bluetoothRxLine[bluetoothRxLength++] = c;
    } else {
      // Переполнение фиксируется один раз на строку. Все следующие
      // символы игнорируются до LF, чтобы не разобрать обрезанный JSON.
      bluetoothRxLength = 0;
      bluetoothRxDiscarding = true;
      Serial.printf("[BT] Строка длиннее %u байт; отбрасываю до LF\n",
                    (unsigned)(sizeof(bluetoothRxLine) - 1));
    }
  }

  xSemaphoreGive(bluetoothMutex);
}

// Запускает и считывает комнатный DS18B20 без длительного ожидания.
void processRoomSensor() {
  uint32_t now = millis();

  if (roomConversionPending &&
      (uint32_t)(now - roomConversionStartedAt) >= ROOM_CONVERSION_MS) {
    float reading = roomSensor.getTempCByIndex(0);
    roomConversionPending = false;

    roomSensorOk = reading != DEVICE_DISCONNECTED_C && isfinite(reading) &&
                   reading >= -55.0f && reading <= 125.0f;
    if (roomSensorOk) {
      roomTemperature = reading;
      Serial.printf("[ROOM DS18B20 GPIO27] %.2f C\n", roomTemperature);
    } else {
      roomTemperature = NAN;
      Serial.println("[ROOM DS18B20 GPIO27] ОШИБКА ЧТЕНИЯ");
    }
  }

  if (!roomConversionPending &&
      (uint32_t)(now - roomLastRequestAt) >= ROOM_REQUEST_MS) {
    roomSensor.requestTemperatures();
    roomConversionStartedAt = now;
    roomLastRequestAt = now;
    roomConversionPending = true;
  }
}

// Отправляет новую комнатную уставку основному контроллеру.
// Сохранение выполняет котёл; при повторном подключении он пришлёт своё
// сохранённое значение обратно в JSON-телеметрии.
void sendRoomTargetToBoiler() {
  // Сначала ставим команду в очередь. Если Bluetooth занят попыткой
  // подключения, изменение уставки не потеряется и будет отправлено позже.
  pendingRoomTargetSend = true;
}

void servicePendingRoomTarget() {
  if (!pendingRoomTargetSend || !bluetoothConnected || !bluetoothMutex) return;
  if (xSemaphoreTake(bluetoothMutex, 0) != pdTRUE) return;

  if (SerialBT.connected()) {
    SerialBT.printf("SET_ROOM_TARGET=%.1f\n", roomTarget);
    Serial.printf("[BT TX] Комнатная уставка отправлена котлу: %.1f C\n", roomTarget);
    pendingRoomTargetSend = false;
  }
  xSemaphoreGive(bluetoothMutex);
}

// Отправляет измеренную комнатную температуру основному контроллеру.
// Передаём только достоверное значение и только при активном SPP-соединении.
// Команда заканчивается LF, как и остальные команды протокола.
// Основной контроллер v4.9 проверяет значение и контролирует свежесть данных; нагрев от комнатной температуры пока не зависит.
void sendRoomTemperatureToBoiler() {
  if (!bluetoothConnected || !roomSensorOk || !isfinite(roomTemperature)) return;
  if (roomTemperature < -40.0f || roomTemperature > 85.0f) return;

  uint32_t now = millis();
  if ((uint32_t)(now - lastRoomTempSentAt) < ROOM_TEMP_SEND_PERIOD_MS) return;
  if (!bluetoothMutex || xSemaphoreTake(bluetoothMutex, 0) != pdTRUE) return;

  if (SerialBT.connected()) {
    lastRoomTempSentAt = now;
    SerialBT.printf("ROOM_TEMP=%.2f\n", roomTemperature);
    Serial.printf("[BT TX] Комнатная температура отправлена котлу: %.2f C\n", roomTemperature);
  }
  xSemaphoreGive(bluetoothMutex);
}

// Вычисляет общий статус с учётом свежести обоих измерений.
void updateSystemStatus() {
  bool boilerDataFresh = bluetoothConnected && lastBoilerPacketAt != 0 &&
                         (uint32_t)(millis() - lastBoilerPacketAt) <= BT_DATA_TIMEOUT_MS;
  if (!boilerDataFresh) boilerSensorOk = false;
  systemError = !bluetoothConnected || !roomSensorOk || !boilerDataFresh ||
                !boilerSensorOk || boilerOverheat;
}

// ====================================================================
// 9. ВСПОМОГАТЕЛЬНЫЕ ФУНКЦИИ
// ====================================================================

// Проверяем, находится ли точка внутри прямоугольной области.
bool pointInRect(int16_t px, int16_t py,
                 int16_t x, int16_t y,
                 int16_t w, int16_t h) {
  return (px >= x && px < x + w &&
          py >= y && py < y + h);
}

// Выводим температуру с одним знаком после запятой.
// Функция очищает только указанную область, чтобы старые цифры
// не оставались на экране при изменении длины числа.
void drawTemperatureValue(float value,
                          int16_t x, int16_t y,
                          int16_t clearW, int16_t clearH,
                          uint8_t textSize,
                          uint16_t color) {
  tft.fillRect(x, y, clearW, clearH, C_PANEL);
  tft.setTextColor(color);
  tft.setTextSize(textSize);
  tft.setCursor(x, y);
  tft.print(value, 1);
}

// Рисуем небольшой индикатор Bluetooth в верхней строке.
// Состояние выводится текстом, поэтому его можно понять и без цвета.
// Формирует строку именно в том виде, в котором она будет показана.
// Это позволяет не перерисовывать экран из-за изменений скрытых десятых.
void makeTemperatureText(char *out, size_t outSize, float value, bool valid) {
  if (valid && isfinite(value)) snprintf(out, outSize, "%.1f", value);
  else snprintf(out, outSize, "--.-");
}

// Синхронизирует кэш с полями, уже нарисованными полной отрисовкой.
// Вызывается после перехода на главный экран или его первоначального вывода.
void captureMainScreenCache() {
  makeTemperatureText(shownRoomTemperature, sizeof(shownRoomTemperature),
                      roomTemperature, roomSensorOk);
  makeTemperatureText(shownRoomTarget, sizeof(shownRoomTarget), roomTarget, true);
  makeTemperatureText(shownBoilerTemperature, sizeof(shownBoilerTemperature),
                      boilerTemperature, boilerSensorOk);
  if (isfinite(boilerTarget))
    snprintf(shownBoilerTarget, sizeof(shownBoilerTarget), "Target: %.1f C", boilerTarget);
  else
    snprintf(shownBoilerTarget, sizeof(shownBoilerTarget), "Target: --.- C");
  for (int i = 0; i < 3; i++) shownHeatingStage[i] = heatingStage[i] ? 1 : 0;
  shownBluetoothState = bluetoothConnected ? 1 : 0;
  shownSystemState = systemError ? 1 : 0;
}

// Рисует только температуру комнаты, если её отображаемое значение изменилось.
void updateRoomTemperatureIfChanged() {
  char value[16];
  makeTemperatureText(value, sizeof(value), roomTemperature, roomSensorOk);
  if (strcmp(value, shownRoomTemperature) == 0) return;

  tft.fillRect(ROOM_X + 12, ROOM_Y + 43, 170, 58, C_PANEL);
  tft.setTextSize(5);
  tft.setTextColor(C_TEXT);
  tft.setCursor(ROOM_X + 14, ROOM_Y + 48);
  tft.print(value);
  tft.setTextSize(2);
  tft.setCursor(ROOM_X + 150, ROOM_Y + 67);
  tft.print("C");
  strcpy(shownRoomTemperature, value);
}

// Перерисовывает только число комнатной уставки при её изменении.
void updateRoomTargetIfChanged() {
  char value[16];
  makeTemperatureText(value, sizeof(value), roomTarget, true);
  if (strcmp(value, shownRoomTarget) == 0) return;

  tft.fillRect(ROOM_X + 208, ROOM_Y + 34, 88, 25, C_PANEL);
  tft.setTextSize(3);
  tft.setTextColor(C_VALUE);
  tft.setCursor(ROOM_X + 211, ROOM_Y + 34);
  tft.print(value);
  strcpy(shownRoomTarget, value);
}

// Температура воды рисуется шрифтом 3 — так же, как при первом выводе панели.
// Область очищается отдельно от строки TARGET, поэтому поля не перекрываются.
void updateBoilerTemperatureIfChanged() {
  char value[16];
  makeTemperatureText(value, sizeof(value), boilerTemperature, boilerSensorOk);
  if (strcmp(value, shownBoilerTemperature) == 0) return;

  tft.fillRect(BOILER_X + 10, BOILER_Y + 25, 145, 31, C_PANEL);
  tft.setTextSize(3);
  tft.setTextColor(C_TEXT);
  tft.setCursor(BOILER_X + 14, BOILER_Y + 27);
  tft.print(value);
  tft.setTextSize(2);
  tft.setCursor(BOILER_X + 112, BOILER_Y + 43);
  tft.print("C");
  strcpy(shownBoilerTemperature, value);
}

// Обновляет строку целевой температуры воды независимо от текущей температуры.
void updateBoilerTargetIfChanged() {
  char value[24];
  if (isfinite(boilerTarget)) snprintf(value, sizeof(value), "Target: %.1f C", boilerTarget);
  else snprintf(value, sizeof(value), "Target: --.- C");
  if (strcmp(value, shownBoilerTarget) == 0) return;

  tft.fillRect(BOILER_X + 12, BOILER_Y + 56, 145, 14, C_PANEL);
  tft.setTextSize(1);
  tft.setTextColor(C_MUTED);
  tft.setCursor(BOILER_X + 14, BOILER_Y + 59);
  tft.print("Target: ");
  tft.setTextColor(C_TEXT);
  if (isfinite(boilerTarget)) tft.print(boilerTarget, 1);
  else tft.print("--.-");
  tft.print(" C");
  strcpy(shownBoilerTarget, value);
}

// Обновляет индикаторы ступеней только при изменении конкретного реле.
void updateHeatingStagesIfChanged() {
  bool changed = false;
  for (int i = 0; i < 3; i++) {
    int8_t state = heatingStage[i] ? 1 : 0;
    if (state != shownHeatingStage[i]) changed = true;
  }
  if (!changed) return;
  drawHeatingStages();
  for (int i = 0; i < 3; i++) shownHeatingStage[i] = heatingStage[i] ? 1 : 0;
}

// Обновляет Bluetooth-индикатор только при подключении/отключении.
void updateBluetoothStatusIfChanged() {
  int8_t state = bluetoothConnected ? 1 : 0;
  if (state == shownBluetoothState) return;
  drawBluetoothStatus();
  shownBluetoothState = state;
}

// Обновляет системный индикатор только при изменении общего статуса.
void updateSystemStatusIfChanged() {
  int8_t state = systemError ? 1 : 0;
  if (state == shownSystemState) return;
  drawSystemStatus();
  shownSystemState = state;
}

// Главный экран: никаких периодических заливок и полной перерисовки.
void updateMainScreenIfChanged() {
  if (currentPage != PAGE_MAIN || keyboardTarget != KEYBOARD_NONE) return;
  updateRoomTemperatureIfChanged();
  updateRoomTargetIfChanged();
  updateBoilerTemperatureIfChanged();
  updateBoilerTargetIfChanged();
  updateHeatingStagesIfChanged();
  updateBluetoothStatusIfChanged();
  updateSystemStatusIfChanged();
}

void drawBluetoothStatus() {
  const int16_t x = 226;
  const int16_t y = 7;
  const int16_t w = 86;
  const int16_t h = 21;

  uint16_t bg = bluetoothConnected ? C_GREEN : C_STAGE_OFF;
  uint16_t fg = C_TEXT;

  tft.fillRoundRect(x, y, w, h, 7, bg);
  tft.drawRoundRect(x, y, w, h, 7, C_BORDER);

  tft.setTextSize(1);
  tft.setTextColor(fg);
  tft.setCursor(x + 10, y + 7);

  if (bluetoothConnected) {
    tft.print("BT CONNECTED");
  } else {
    tft.print("BT OFF");
  }
}

// Рисуем общий индикатор состояния системы в правой части нижней панели.
// Зелёный круг — ошибок нет; красный — обнаружена ошибка.
void drawSystemStatus() {
  const int16_t cx = 284;
  const int16_t cy = 195;
  const uint16_t color = systemError ? C_ERROR : C_GREEN;

  // Рисуем обводку и заполненный круг.
  tft.fillCircle(cx, cy, 13, C_BORDER);
  tft.fillCircle(cx, cy, 10, color);

  // Подпись под индикатором.
  tft.fillRect(264, 220, 48, 10, C_PANEL);
  tft.setTextSize(1);
  tft.setTextColor(systemError ? C_ERROR : C_ACCENT_DARK);
  tft.setCursor(280, 217);
  tft.print(systemError ? "ERROR" : "OK");
}

// Рисуем три индикатора ТЭНов.
// Они находятся слева/по центру нижней панели рядом с температурой воды.
void drawHeatingStages() {
  const int16_t startX = 174;
  const int16_t y = 190;
  const int16_t w = 25;
  const int16_t h = 22;
  const int16_t gap = 8;

  tft.setTextSize(1);
  tft.setTextColor(C_MUTED);
  tft.setCursor(startX, 174);
  tft.print("HEATING");

  for (int i = 0; i < 3; i++) {
    int16_t x = startX + i * (w + gap);
    uint16_t fill = heatingStage[i] ? C_MAGENTA : C_STAGE_OFF;
    uint16_t text = heatingStage[i] ? C_WHITE : C_TEXT;

    tft.fillRoundRect(x, y, w, h, 5, fill);
    tft.drawRoundRect(x, y, w, h, 5, C_BORDER);

    tft.setTextSize(1);
    tft.setTextColor(text);
    tft.setCursor(x + 11, y + 7);
    tft.print(i + 1);
  }
}

// ====================================================================
// 9. ОТРИСОВКА ВЕРХНЕЙ СТРОКИ
// ====================================================================

// Небольшой значок-шестерёнка в верхней строке. Он добавлен в свободное
// место между заголовком и индикатором Bluetooth; прочая геометрия не меняется.
void drawSettingsGear() {
  const int16_t cx = 208;
  const int16_t cy = 17;
  for (int i = 0; i < 8; i++) {
    float a = i * 0.785398f;
    int16_t x1 = cx + (int16_t)(7 * cosf(a));
    int16_t y1 = cy + (int16_t)(7 * sinf(a));
    int16_t x2 = cx + (int16_t)(11 * cosf(a));
    int16_t y2 = cy + (int16_t)(11 * sinf(a));
    tft.drawLine(x1, y1, x2, y2, C_TEXT);
  }
  tft.drawCircle(cx, cy, 7, C_TEXT);
  tft.fillCircle(cx, cy, 3, C_TEXT);
}

void drawHeader() {
  // Фон верхней строки.
  tft.fillRect(0, 0, SCREEN_W, HEADER_H, C_BACKGROUND);
  tft.drawFastHLine(0, HEADER_H - 1, SCREEN_W, C_BORDER);

  // Заголовок интерфейса.
  tft.setTextSize(2);
  tft.setTextColor(C_TEXT);
  tft.setCursor(10, 10);
  tft.print("ROOM THERMOSTAT");

  // Значок настроек расположен в свободном месте заголовка.
  drawSettingsGear();

  // Справа от заголовка показываем Bluetooth.
  drawBluetoothStatus();
}

// ====================================================================
// 10. ОТРИСОВКА КАРТОЧКИ КОМНАТНОЙ ТЕМПЕРАТУРЫ
// ====================================================================

void drawRoomPanel() {
  // Фон и рамка карточки.
  tft.fillRoundRect(ROOM_X, ROOM_Y, ROOM_W, ROOM_H, 12, C_PANEL);
  tft.drawRoundRect(ROOM_X, ROOM_Y, ROOM_W, ROOM_H, 12, C_BORDER);

  // Название текущей температуры комнаты.
  tft.setTextSize(1);
  tft.setTextColor(C_MUTED);
  tft.setCursor(ROOM_X + 14, ROOM_Y + 14);
  tft.print("ROOM TEMPERATURE");

  // Крупное значение температуры: если датчик неисправен — показываем прочерк.
  tft.setTextSize(5);
  tft.setTextColor(C_TEXT);
  tft.setCursor(ROOM_X + 14, ROOM_Y + 48);
  if (roomSensorOk && isfinite(roomTemperature)) tft.print(roomTemperature, 1);
  else tft.print("--.-");

  // Символ градусов и буква C.
  tft.setTextSize(2);
  tft.setCursor(ROOM_X + 150, ROOM_Y + 67);
  tft.print("C");

  // Правая часть карточки — уставка комнаты.
  tft.setTextSize(1);
  tft.setTextColor(C_TEXT);
  tft.setCursor(ROOM_X + 224, ROOM_Y + 14);
  tft.print("TARGET");

  // Значение уставки — размер и координаты из последней ручной настройки.
  tft.fillRect(ROOM_X + 208, ROOM_Y + 34, 88, 25, C_PANEL);
  tft.setTextSize(3);
  tft.setTextColor(C_VALUE);
  tft.setCursor(ROOM_X + 211, ROOM_Y + 34);
  tft.print(roomTarget, 1);

  // Кнопка уменьшения уставки.
  tft.fillRoundRect(BTN_MINUS_X, BTN_Y, BTN_W, BTN_H, 7, C_ACCENT);
  tft.drawRoundRect(BTN_MINUS_X, BTN_Y, BTN_W, BTN_H, 7, C_ACCENT_DARK);
  tft.setTextSize(3);
  tft.setTextColor(C_TEXT);
  tft.setCursor(BTN_MINUS_X + 16, BTN_Y + 8);
  tft.print("-");

  // Кнопка увеличения уставки.
  tft.fillRoundRect(BTN_PLUS_X, BTN_Y, BTN_W, BTN_H, 7, C_ACCENT);
  tft.drawRoundRect(BTN_PLUS_X, BTN_Y, BTN_W, BTN_H, 7, C_ACCENT_DARK);
  tft.setTextSize(3);
  tft.setTextColor(C_TEXT);
  tft.setCursor(BTN_PLUS_X + 15, BTN_Y + 8);
  tft.print("+");
}

// ====================================================================
// 11. ОТРИСОВКА КАРТОЧКИ ТЕМПЕРАТУРЫ КОТЛА
// ====================================================================

void drawBoilerPanel() {
  // Фон и рамка нижней карточки.
  tft.fillRoundRect(BOILER_X, BOILER_Y,
                    BOILER_W, BOILER_H, 12, C_PANEL);
  tft.drawRoundRect(BOILER_X, BOILER_Y,
                    BOILER_W, BOILER_H, 12, C_BORDER);

  // Подпись температуры теплоносителя.
  tft.setTextSize(1);
  tft.setTextColor(C_MUTED);
  tft.setCursor(BOILER_X + 14, BOILER_Y + 14);
  tft.print("BOILER WATER");

  // Текущая температура воды крупными цифрами.
  tft.setTextSize(3);
  tft.setTextColor(C_TEXT);
  tft.setCursor(BOILER_X + 14, BOILER_Y + 27);
  if (boilerSensorOk && isfinite(boilerTemperature)) tft.print(boilerTemperature, 1);
  else tft.print("--.-");

  // Единица измерения.
  tft.setTextSize(2);
  tft.setCursor(BOILER_X + 112, BOILER_Y + 43);
  tft.print("C");

  // Целевая температура теплоносителя.
  tft.setTextSize(1);
  tft.setTextColor(C_MUTED);
  tft.setCursor(BOILER_X + 14, BOILER_Y + 59);
  tft.print("Target: ");
  tft.setTextColor(C_TEXT);
  if (isfinite(boilerTarget)) tft.print(boilerTarget, 1);
  else tft.print("--.-");
  tft.print(" C");

  // Индикаторы трёх ступеней нагрева.
  drawHeatingStages();

  // Общий индикатор состояния системы — внизу справа.
  drawSystemStatus();
}

// Совместимая обёртка: фактически обновляются только изменившиеся поля.
void drawDynamicData() {
  updateMainScreenIfChanged();
}

// ====================================================================
// 12. ПОЛНАЯ ОТРИСОВКА ИНТЕРФЕЙСА
// ====================================================================

// Рисуем стрелки переключения между страницами настроек и статуса.
void drawPageArrows() {
  tft.fillRoundRect(276, 5, 36, 24, 6, C_ACCENT);
  tft.drawRoundRect(276, 5, 36, 24, 6, C_ACCENT_DARK);
  tft.drawLine(284, 12, 290, 17, C_TEXT);
  tft.drawLine(290, 17, 284, 22, C_TEXT);
  tft.drawLine(304, 12, 298, 17, C_TEXT);
  tft.drawLine(298, 17, 304, 22, C_TEXT);
}

void drawPageBackLabel() {
  tft.setTextSize(2);
  tft.setTextColor(C_TEXT);
  tft.setCursor(8, 10);
  tft.print("<");
}

void drawSettingsPage() {
  tft.fillScreen(C_BACKGROUND);
  tft.fillRect(0, 0, SCREEN_W, HEADER_H, C_BACKGROUND);
  tft.drawFastHLine(0, HEADER_H - 1, SCREEN_W, C_BORDER);
  drawPageBackLabel();
  tft.setTextSize(2); tft.setTextColor(C_TEXT); tft.setCursor(34, 10);
  tft.print("NETWORK SETTINGS");
  drawPageArrows();

  // Кнопка сканирования Wi-Fi.
  tft.fillRoundRect(8, 40, 100, 25, 5, C_ACCENT);
  tft.drawRoundRect(8, 40, 100, 25, 5, C_ACCENT_DARK);
  tft.setTextSize(1); tft.setTextColor(C_TEXT); tft.setCursor(20, 49);
  tft.print("SCAN WI-FI");

  tft.setTextColor(C_MUTED); tft.setCursor(116, 49); tft.print("NETWORK:");
  tft.setTextColor(C_TEXT); tft.setCursor(116, 59);
  if (selectedWifiSsid.length()) tft.print(selectedWifiSsid.substring(0, 22));
  else tft.print("not selected");

  // Список найденных сетей — до пяти строк.
  for (int i = 0; i < 5; i++) {
    int y = 70 + i * 21;
    uint16_t fill = (i < scannedCount && scannedSsid[i] == selectedWifiSsid) ? C_ACCENT : C_PANEL;
    tft.fillRoundRect(8, y, 142, 18, 3, fill);
    tft.drawRoundRect(8, y, 142, 18, 3, C_BORDER);
    tft.setTextSize(1); tft.setTextColor(C_TEXT); tft.setCursor(13, y + 6);
    if (i < scannedCount) {
      String label = scannedSsid[i];
      if (label.length() > 15) label = label.substring(0, 15);
      tft.print(label);
      tft.setCursor(118, y + 6); tft.print(scannedRssi[i]);
    } else if (i == 0 && scannedCount == 0) {
      tft.print("No scan results");
    }
  }

  // Поля пароля и MQTT.
  tft.setTextSize(1); tft.setTextColor(C_MUTED); tft.setCursor(160, 76); tft.print("WI-FI PASSWORD");
  tft.fillRoundRect(158, 82, 154, 23, 4, C_PANEL); tft.drawRoundRect(158, 82, 154, 23, 4, C_BORDER);
  tft.setTextColor(C_TEXT); tft.setCursor(164, 91);
  if (wifiPasswordInput.length()) tft.print("********"); else tft.print("Tap to enter");

  tft.setTextColor(C_MUTED); tft.setCursor(160, 113); tft.print("MQTT BROKER");
  tft.fillRoundRect(158, 119, 154, 23, 4, C_PANEL); tft.drawRoundRect(158, 119, 154, 23, 4, C_BORDER);
  tft.setTextColor(C_TEXT); tft.setCursor(164, 128);
  if (mqttHostInput.length()) tft.print(mqttHostInput.substring(0, 23)); else tft.print("Tap to enter");

  tft.setTextColor(C_MUTED); tft.setCursor(160, 151); tft.print("PORT");
  tft.fillRoundRect(196, 145, 34, 24, 4, C_PANEL); tft.drawRoundRect(196, 145, 34, 24, 4, C_BORDER);
  tft.setTextColor(C_TEXT); tft.setCursor(201, 154); tft.print(mqttPortInput);
  tft.fillRoundRect(236, 145, 28, 24, 4, C_ACCENT); tft.setCursor(246, 154); tft.print("-");
  tft.fillRoundRect(270, 145, 28, 24, 4, C_ACCENT); tft.setCursor(280, 154); tft.print("+");

  tft.setTextColor(C_MUTED); tft.setCursor(160, 181); tft.print("SAFE WATER TARGET");
  tft.fillRoundRect(196, 174, 34, 24, 4, C_PANEL); tft.drawRoundRect(196, 174, 34, 24, 4, C_BORDER);
  tft.setTextColor(C_TEXT); tft.setCursor(202, 183); tft.print(safeTemperatureInput, 0);
  tft.fillRoundRect(236, 174, 28, 24, 4, C_ACCENT); tft.setCursor(246, 183); tft.print("-");
  tft.fillRoundRect(270, 174, 28, 24, 4, C_ACCENT); tft.setCursor(280, 183); tft.print("+");

  tft.fillRoundRect(158, 207, 154, 25, 5, C_GREEN);
  tft.drawRoundRect(158, 207, 154, 25, 5, C_BORDER);
  tft.setTextColor(C_TEXT); tft.setCursor(204, 216); tft.print("SAVE");
}

void drawNetworkStatusPage() {
  tft.fillScreen(C_BACKGROUND);
  tft.fillRect(0, 0, SCREEN_W, HEADER_H, C_BACKGROUND);
  tft.drawFastHLine(0, HEADER_H - 1, SCREEN_W, C_BORDER);
  drawPageBackLabel();
  tft.setTextSize(2); tft.setTextColor(C_TEXT); tft.setCursor(34, 10);
  tft.print("NETWORK STATUS");
  drawPageArrows();

  auto row = [](int y, const char *label, const String &value, uint16_t color) {
    tft.setTextSize(1); tft.setTextColor(C_MUTED); tft.setCursor(12, y); tft.print(label);
    tft.setTextColor(color); tft.setCursor(126, y); tft.print(value);
  };
  row(49, "WI-FI", wifiConnectedRemote ? "CONNECTED" : "DISCONNECTED", wifiConnectedRemote ? C_GREEN : C_ERROR);
  row(73, "SSID", selectedWifiSsid.length() ? selectedWifiSsid : String("--"), C_TEXT);
  row(97, "SIGNAL", wifiConnectedRemote ? String(wifiRssiRemote) + " dBm" : String("--"), C_TEXT);
  row(121, "IP ADDRESS", wifiConnectedRemote ? wifiIpRemote : String("--"), C_TEXT);
  row(145, "MQTT", mqttConnectedRemote ? "CONNECTED" : "DISCONNECTED", mqttConnectedRemote ? C_GREEN : C_ERROR);
  row(169, "BROKER", mqttHostRemote.length() ? mqttHostRemote + ":" + String(mqttPortRemote) : String("--"), C_TEXT);
  String age = mqttLastExchangeMs ? String(mqttLastExchangeMs / 1000) + " s ago" : String("no data");
  row(193, "LAST MQTT EXCHANGE", age, C_TEXT);
  row(217, "BLUETOOTH", bluetoothConnected ? "CONNECTED" : "DISCONNECTED", bluetoothConnected ? C_GREEN : C_ERROR);
}

void drawKeyboard() {
  tft.fillScreen(C_BACKGROUND);
  tft.setTextSize(2); tft.setTextColor(C_TEXT); tft.setCursor(8, 10);
  tft.print(keyboardTarget == KEYBOARD_WIFI_PASSWORD ? "WI-FI PASSWORD" :
            keyboardTarget == KEYBOARD_MQTT_HOST ? "MQTT BROKER" : "MQTT PORT");
  tft.fillRoundRect(8, 36, 304, 28, 5, C_PANEL); tft.drawRoundRect(8, 36, 304, 28, 5, C_BORDER);
  tft.setTextSize(1); tft.setTextColor(C_TEXT); tft.setCursor(14, 47);
  tft.print(keyboardBuffer.substring(0, 48));

  const char *normalRows[] = {"1234567890", "QWERTYUIOP", "ASDFGHJKL", "ZXCVBNM.-_"};
  const char *symbolRows[] = {"!@#$%^&*()", "[]{}<>+=-", ";:,.?/\\_", "~`|\\ "};
  const char **rows = (keyboardMode == 2) ? symbolRows : normalRows;
  const int rowY[] = {76, 101, 126, 151};
  for (int r = 0; r < 4; r++) {
    int count = strlen(rows[r]);
    int keyW = (300 - (count - 1) * 2) / count;
    int startX = 10;
    for (int i = 0; i < count; i++) {
      int x = startX + i * (keyW + 2);
      tft.fillRoundRect(x, rowY[r], keyW, 21, 3, C_PANEL);
      tft.drawRoundRect(x, rowY[r], keyW, 21, 3, C_BORDER);
      tft.setTextSize(1); tft.setTextColor(C_TEXT); tft.setCursor(x + keyW / 2 - 3, rowY[r] + 7);
      char c = rows[r][i]; if (keyboardMode == 1 && c >= 'A' && c <= 'Z') c = c - 'A' + 'a';
      tft.print(c);
    }
  }
  tft.fillRoundRect(10, 181, 54, 23, 4, C_ACCENT); tft.setTextColor(C_TEXT); tft.setCursor(20, 189); tft.print(keyboardMode == 2 ? "ABC" : keyboardMode == 1 ? "abc" : "SHIFT");
  tft.fillRoundRect(68, 181, 70, 23, 4, C_ACCENT); tft.setCursor(84, 189); tft.print("SPACE");
  tft.fillRoundRect(142, 181, 54, 23, 4, C_ACCENT); tft.setCursor(156, 189); tft.print("DEL");
  tft.fillRoundRect(200, 181, 48, 23, 4, C_ACCENT); tft.setCursor(210, 189); tft.print("CLEAR");
  tft.fillRoundRect(252, 181, 60, 23, 4, C_GREEN); tft.setCursor(270, 189); tft.print("OK");
  tft.setTextSize(1); tft.setTextColor(C_MUTED); tft.setCursor(10, 222); tft.print("Tap keys to enter text");
}

void drawInterface() {
  if (keyboardTarget != KEYBOARD_NONE) { drawKeyboard(); return; }
  if (currentPage == PAGE_SETTINGS) { drawSettingsPage(); return; }
  if (currentPage == PAGE_NETWORK_STATUS) { drawNetworkStatusPage(); return; }
  tft.fillScreen(C_BACKGROUND);
  drawHeader();
  drawRoomPanel();
  drawBoilerPanel();
  captureMainScreenCache();
}


// ====================================================================
// 13. ПРЕОБРАЗОВАНИЕ СЫРЫХ КООРДИНАТ СЕНСОРА
// ====================================================================

bool readTouchPoint(int16_t &screenX, int16_t &screenY) {
  // Если сенсор не нажат, сразу возвращаем false.
  if (!touch.touched()) {
    return false;
  }

  // Получаем исходные координаты XPT2046.
  TS_Point p = touch.getPoint();

  // Преобразуем диапазон сырых значений в координаты экрана.
  // Это та же предварительная схема, которая применялась в тесте.
  screenX = map(p.x, 200, 3900, 0, tft.width() - 1);
  screenY = map(p.y, 200, 3900, 0, tft.height() - 1);

  // Ограничиваем координаты физическими границами дисплея.
  screenX = constrain(screenX, 0, tft.width() - 1);
  screenY = constrain(screenY, 0, tft.height() - 1);

  // Выводим диагностические данные в Serial Monitor.
  Serial.print("[TOUCH] raw X=");
  Serial.print(p.x);
  Serial.print(" Y=");
  Serial.print(p.y);
  Serial.print(" Z=");
  Serial.print(p.z);
  Serial.print(" -> screen X=");
  Serial.print(screenX);
  Serial.print(" Y=");
  Serial.println(screenY);

  return true;
}

// ====================================================================
// 14. ОБРАБОТКА НАЖАТИЙ НА КНОПКИ УСТАВКИ
// ====================================================================

String toHexString(const String &input) {
  const char hex[] = "0123456789ABCDEF";
  String out; out.reserve(input.length() * 2);
  for (unsigned int i = 0; i < input.length(); i++) {
    uint8_t b = (uint8_t)input[i];
    out += hex[b >> 4]; out += hex[b & 0x0F];
  }
  return out;
}

bool sendNetworkSettings() {
  if (!bluetoothConnected || !bluetoothMutex ||
      xSemaphoreTake(bluetoothMutex, 0) != pdTRUE) {
    Serial.println("[CFG] Bluetooth не подключён или занят — параметры не отправлены");
    return false;
  }
  bool sent = false;
  if (SerialBT.connected()) {
    if (wifiSettingsDirty) {
      if (selectedWifiSsid.length() == 0) {
        Serial.println("[CFG] Сначала выберите Wi-Fi сеть из списка");
        xSemaphoreGive(bluetoothMutex);
        return false;
      }
      String wifiCmd = "CFG_WIFI=" + toHexString(selectedWifiSsid) + "," + toHexString(wifiPasswordInput);
      SerialBT.println(wifiCmd);
    }
    String mqttCmd = "CFG_MQTT=" + toHexString(mqttHostInput) + "," + String(mqttPortInput) + "," + String(safeTemperatureInput, 1);
    SerialBT.println(mqttCmd);
    sent = true;
  }
  xSemaphoreGive(bluetoothMutex);
  if (sent) {
    wifiSettingsDirty = false;
    Serial.println("[CFG] Изменённые сетевые параметры отправлены котлу");
  }
  return sent;
}

// Сканирование Wi-Fi выполняется в отдельной задаче: синхронный вызов
// WiFi.scanNetworks() может длиться несколько секунд и не должен
// останавливать обработку сенсорного экрана.
void wifiScanTask(void *parameter) {
  (void)parameter;
  Serial.println("[WIFI SCAN] Фоновый поиск сетей запущен");
  WiFi.mode(WIFI_STA);
  int count = WiFi.scanNetworks(false, true);
  scannedCount = 0;
  if (count > 0) {
    for (int i = 0; i < count && scannedCount < 5; i++) {
      scannedSsid[scannedCount] = WiFi.SSID(i);
      scannedRssi[scannedCount] = WiFi.RSSI(i);
      scannedCount++;
    }
  }
  scanTaskResult = count;
  WiFi.scanDelete();
  scanFinished = true;
  wifiScanTaskHandle = nullptr;
  vTaskDelete(nullptr);
}

void scanWifiNetworks() {
  if (scanInProgress) return;
  scanInProgress = true;
  scanFinished = false;
  Serial.println("[WIFI SCAN] Запуск фонового поиска сетей на CYD");
  tft.fillScreen(C_BACKGROUND);
  tft.setTextSize(2); tft.setTextColor(C_TEXT); tft.setCursor(20, 105); tft.print("SCANNING WI-FI...");
  BaseType_t created = xTaskCreatePinnedToCore(
      wifiScanTask, "WifiScan", 4096, nullptr, 1, &wifiScanTaskHandle, 0);
  if (created != pdPASS) {
    scanInProgress = false;
    wifiScanTaskHandle = nullptr;
    Serial.println("[WIFI SCAN] Не удалось создать задачу сканирования");
    drawInterface();
  }
}

void serviceWifiScanResult() {
  if (!scanFinished) return;
  scanFinished = false;
  scanInProgress = false;
  Serial.printf("[WIFI SCAN] Завершено; найдено сетей: %u (результат=%d)\n",
                scannedCount, scanTaskResult);
  currentPage = PAGE_SETTINGS;
  drawInterface();
}

void openKeyboard(KeyboardTarget target, const String &initial) {
  keyboardTarget = target;
  settingsDirty = true;
  keyboardBuffer = initial;
  keyboardMode = 0;
  drawInterface();
}

void handleKeyboardTouch(int16_t x, int16_t y) {
  if (y >= 181 && y < 207) {
    if (x < 66) keyboardMode = (keyboardMode + 1) % 3;
    else if (x < 140) keyboardBuffer += ' ';
    else if (x < 198) { if (keyboardBuffer.length()) keyboardBuffer.remove(keyboardBuffer.length() - 1); }
    else if (x < 250) keyboardBuffer = "";
    else {
      if (keyboardTarget == KEYBOARD_WIFI_PASSWORD) wifiPasswordInput = keyboardBuffer;
      else if (keyboardTarget == KEYBOARD_MQTT_HOST) mqttHostInput = keyboardBuffer;
      else if (keyboardTarget == KEYBOARD_MQTT_PORT) mqttPortInput = (uint16_t)constrain(keyboardBuffer.toInt(), 1, 65535);
      keyboardTarget = KEYBOARD_NONE;
    }
    drawInterface(); return;
  }
  const char *normalRows[] = {"1234567890", "QWERTYUIOP", "ASDFGHJKL", "ZXCVBNM.-_"};
  const char *symbolRows[] = {"!@#$%^&*()", "[]{}<>+=-", ";:,.?/\\_", "~`|\\ "};
  const char **rows = (keyboardMode == 2) ? symbolRows : normalRows;
  const int rowY[] = {76, 101, 126, 151};
  for (int r = 0; r < 4; r++) {
    if (y < rowY[r] || y >= rowY[r] + 21) continue;
    int count = strlen(rows[r]);
    int keyW = (300 - (count - 1) * 2) / count;
    int index = (x - 10) / (keyW + 2);
    if (index >= 0 && index < count && x >= 10 && x < 310) {
      char c = rows[r][index];
      if (keyboardMode == 1 && c >= 'A' && c <= 'Z') c = c - 'A' + 'a';
      if (keyboardBuffer.length() < 63) keyboardBuffer += c;
      drawInterface(); return;
    }
  }
}

void handleSettingsTouch(int16_t x, int16_t y) {
  if (y < HEADER_H && x < 42) { currentPage = PAGE_MAIN; drawInterface(); return; }
  if (y < HEADER_H && x >= 270) {
    currentPage = (currentPage == PAGE_SETTINGS) ? PAGE_NETWORK_STATUS : PAGE_SETTINGS;
    drawInterface(); return;
  }
  if (currentPage == PAGE_NETWORK_STATUS) return;

  if (pointInRect(x, y, 8, 40, 100, 25)) { scanWifiNetworks(); return; }
  for (int i = 0; i < scannedCount; i++) {
    if (pointInRect(x, y, 8, 70 + i * 21, 142, 18)) {
      selectedWifiSsid = scannedSsid[i];
      wifiSettingsDirty = true;
      wifiPasswordInput = ""; // Для новой сети пароль вводится заново.
      settingsDirty = true;
      drawInterface(); return;
    }
  }
  if (pointInRect(x, y, 158, 82, 154, 23)) { wifiSettingsDirty = true; openKeyboard(KEYBOARD_WIFI_PASSWORD, wifiPasswordInput); return; }
  if (pointInRect(x, y, 158, 119, 154, 23)) { openKeyboard(KEYBOARD_MQTT_HOST, mqttHostInput); return; }
  if (pointInRect(x, y, 196, 145, 34, 24)) { openKeyboard(KEYBOARD_MQTT_PORT, String(mqttPortInput)); return; }
  if (pointInRect(x, y, 236, 145, 28, 24)) { mqttPortInput = max((uint16_t)1, (uint16_t)(mqttPortInput - 1)); settingsDirty = true; }
  if (pointInRect(x, y, 270, 145, 28, 24)) { mqttPortInput = min((uint16_t)65535, (uint16_t)(mqttPortInput + 1)); settingsDirty = true; }
  if (pointInRect(x, y, 236, 174, 28, 24)) { safeTemperatureInput = max(20.0f, safeTemperatureInput - 1.0f); settingsDirty = true; }
  if (pointInRect(x, y, 270, 174, 28, 24)) { safeTemperatureInput = min(60.0f, safeTemperatureInput + 1.0f); settingsDirty = true; }
  if (pointInRect(x, y, 158, 207, 154, 25)) { if (sendNetworkSettings()) { settingsDirty = false; currentPage = PAGE_NETWORK_STATUS; } drawInterface(); return; }
  drawInterface();
}

void processTouch() {
  int16_t x;
  int16_t y;

  bool isDown = readTouchPoint(x, y);

  // Обрабатываем только новое касание, а не каждую итерацию,
  // пока палец продолжает удерживаться на экране.
  if (!isDown) {
    touchWasDown = false;
    return;
  }

  if (touchWasDown) {
    return;
  }

  touchWasDown = true;

  // Защита от случайного повторного срабатывания.
  uint32_t now = millis();
  if (now - lastTouchAt < TOUCH_DEBOUNCE_MS) {
    return;
  }
  lastTouchAt = now;

  if (keyboardTarget != KEYBOARD_NONE) { handleKeyboardTouch(x, y); return; }
  if (currentPage != PAGE_MAIN) { handleSettingsTouch(x, y); return; }

  // Значок-шестерёнка открывает настройки; геометрия основного экрана
  // в остальных областях остаётся прежней.
  if (pointInRect(x, y, 194, 4, 28, 26)) {
    currentPage = PAGE_SETTINGS;
    drawInterface();
    return;
  }

  // Нажата кнопка уменьшения комнатной уставки.
  if (pointInRect(x, y, BTN_MINUS_X, BTN_Y, BTN_W, BTN_H)) {
    roomTarget -= ROOM_TARGET_STEP;

    if (roomTarget < ROOM_TARGET_MIN) {
      roomTarget = ROOM_TARGET_MIN;
    }

    Serial.print("[UI] Уставка комнаты уменьшена: ");
    Serial.println(roomTarget, 1);

    sendRoomTargetToBoiler(); // Котёл проверит значение и сохранит его в своей NVS.
    updateMainScreenIfChanged();
    return;
  }

  // Нажата кнопка увеличения комнатной уставки.
  if (pointInRect(x, y, BTN_PLUS_X, BTN_Y, BTN_W, BTN_H)) {
    roomTarget += ROOM_TARGET_STEP;

    if (roomTarget > ROOM_TARGET_MAX) {
      roomTarget = ROOM_TARGET_MAX;
    }

    Serial.print("[UI] Уставка комнаты увеличена: ");
    Serial.println(roomTarget, 1);

    sendRoomTargetToBoiler(); // Котёл проверит значение и сохранит его в своей NVS.
    updateMainScreenIfChanged();
    return;
  }
}

// ====================================================================
// 15. ИНИЦИАЛИЗАЦИЯ
// ====================================================================

void setup() {
  // Запускаем последовательный порт для диагностических сообщений.
  Serial.begin(115200);
  delay(500);

  Serial.println();
  Serial.println("==============================================");
  Serial.println("CYD ROOM THERMOSTAT - MANUAL UI + BLUETOOTH v1.8.3");
  Serial.println("Board: ESP32-2432S028");
  Serial.println("LCD: ST7789");
  Serial.println("Touch: XPT2046");
  Serial.println("==============================================");

  // Включаем подсветку дисплея.
  pinMode(TFT_BL_PIN, OUTPUT);
  digitalWrite(TFT_BL_PIN, HIGH);

  // Запускаем SPI дисплея на штатных выводах CYD.
  SPI.begin(TFT_SCLK_PIN, TFT_MISO_PIN, TFT_MOSI_PIN, TFT_CS_PIN);

  // Инициализируем ST7789 с физическим разрешением 240x320.
  tft.init(240, 320);

  // Устанавливаем проверенную альбомную ориентацию 320x240.
  tft.setRotation(1);

  // КРИТИЧЕСКАЯ НАСТРОЙКА: на этом экземпляре CYD цвета корректны
  // именно при выключенной инверсии дисплея.
  tft.invertDisplay(false);

  // Запрещаем автоматический перенос текста на следующую строку.
  tft.setTextWrap(false);

  // Выводим фактическое разрешение после установки ориентации.
  Serial.print("TFT width: ");
  Serial.println(tft.width());
  Serial.print("TFT height: ");
  Serial.println(tft.height());

  // Запускаем отдельную SPI-шину сенсорного контроллера.
  touchSPI.begin(TOUCH_SCLK_PIN,
                 TOUCH_MISO_PIN,
                 TOUCH_MOSI_PIN,
                 TOUCH_CS_PIN);

  // Инициализируем XPT2046 на выделенной SPI-шине.
  touch.begin(touchSPI);

  // Устанавливаем проверенную ориентацию сенсора.
  touch.setRotation(3);

  Serial.println("Touch controller initialized.");
  // Инициализируем комнатный датчик на GPIO27 (CH1).
  roomSensor.begin();
  roomSensor.setResolution(12);
  roomSensor.setWaitForConversion(false);
  Serial.printf("[ROOM DS18B20] Найдено датчиков: %u на GPIO%d\n",
                roomSensor.getDeviceCount(), ROOM_SENSOR_PIN);
  roomLastRequestAt = millis() - ROOM_REQUEST_MS; // Первое измерение запускаем сразу.

  // Запускаем Bluetooth Classic в режиме клиента.
  SerialBT.setPin(BT_PAIR_PIN);
  bluetoothMutex = xSemaphoreCreateMutex();
  if (!bluetoothMutex) {
    Serial.println("[BT] ОШИБКА: не удалось создать mutex Bluetooth");
  } else if (!SerialBT.begin("CYD_Room_Thermostat", true)) {
    Serial.println("[BT] Не удалось запустить Bluetooth-клиент");
  } else {
    Serial.println("[BT] Клиент запущен; сервер: Boiler_Thermostat; PIN: 2468");
    BaseType_t taskCreated = xTaskCreatePinnedToCore(
        bluetoothConnectionTask, "BluetoothConnect", 6144, nullptr, 2,
        &bluetoothTaskHandle, 0);
    if (taskCreated == pdPASS) {
      Serial.println("[BT] Фоновая задача подключения запущена на Core 0");
    } else {
      Serial.println("[BT] ОШИБКА: не удалось создать задачу подключения");
    }
  }

  // Рисуем начальный экран.
  drawInterface();

  Serial.println("[BOOT] Интерфейс комнатного термостата готов.");
}

// ====================================================================
// 16. ОСНОВНОЙ ЦИКЛ
// ====================================================================

void loop() {
  // Основной цикл никогда не выполняет блокирующий connect() или Wi-Fi scan.
  // Поэтому сенсор, датчик и интерфейс продолжают работать независимо
  // от длительности попытки Bluetooth-подключения и поиска сетей.
  processTouch();
  processRoomSensor();
  if (bluetoothConnected) processBluetoothInput();
  servicePendingRoomTarget();
  sendRoomTemperatureToBoiler();
  serviceWifiScanResult();

  // Статус проверяется часто, но перерисовка главного экрана происходит
  // только если изменилось само отображаемое состояние.
  updateSystemStatus();
  if (currentPage == PAGE_MAIN && keyboardTarget == KEYBOARD_NONE) {
    updateMainScreenIfChanged();
  } else {
    // Для страницы сетевого статуса пока сохраняем периодическое обновление:
    // там отображаются RSSI/IP/MQTT, которые приходят асинхронно.
    uint32_t now = millis();
    if ((uint32_t)(now - lastScreenUpdateAt) >= SCREEN_UPDATE_MS) {
      lastScreenUpdateAt = now;
      if (currentPage == PAGE_NETWORK_STATUS && keyboardTarget == KEYBOARD_NONE)
        drawNetworkStatusPage();
    }
  }

  delay(5);
}
