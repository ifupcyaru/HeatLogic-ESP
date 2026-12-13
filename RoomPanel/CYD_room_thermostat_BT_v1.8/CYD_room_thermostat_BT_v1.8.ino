/*
  CYD_room_thermostat_BT_v1.8.ino — АВТОЯРКОСТЬ + РУЧНОЙ ИНТЕРФЕЙС + BLUETOOTH
  --------------------------------------------------------------------
  ДАТА: 13.12.2026
  ИЗМЕНЕНИЯ ВЕРСИИ 1.8:
    - Добавлено автоматическое управление яркостью подсветки по фоторезистору
      CYD на GPIO34.
    - Подсветка управляется PWM через GPIO21; частота 1 кГц, разрешение 8 бит.
    - Показания фоторезистора фильтруются, яркость изменяется постепенно.
    - В полной темноте сохраняется минимальная подсветка, чтобы экран
      оставался различимым; при ярком освещении яркость увеличивается.
    - Добавлена периодическая диагностика ADC и установленной яркости в Serial.
    - Геометрия, цвета, размеры, шрифты, ориентация, сенсорные зоны и
      отрисовка интерфейса версии 1.7 не изменялись.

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

  ИНТЕРФЕЙС: геометрия, цвета, расположение элементов и зоны касания
  перенесены из ручной версии CYD_room_thermostat_UI.ino без изменений.
  Сохранены ориентация TFT 1, touch 3 и отключённая инверсия цветов.

  ВАЖНО:
    - Автояркость использует штатный фоторезистор GPIO34 и подсветку GPIO21.
    - Комнатная температура берётся с локального DS18B20 на GPIO27 CYD.
    - Температура воды и ступени нагрева принимаются от Boiler_Thermostat.
    - Основной контроллер использует прошивку v4.4.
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
    BL   = GPIO21 (PWM, автоматическая яркость)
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
static const int LIGHT_SENSOR_PIN = 34;  // Штатный фоторезистор CYD (только вход ADC).

// Параметры автоматической яркости. Значения ADC — стартовая калибровка
// для типового CYD: примерно 0,08 В при ярком освещении и около 1,0 В
// в темноте. После установки на конкретном экземпляре диапазон можно
// уточнить по сообщениям [AUTO-BRIGHTNESS] в Serial Monitor.
static const uint32_t BACKLIGHT_PWM_FREQ = 1000; // 1 кГц — щадящая частота для ключа подсветки.
static const uint8_t BACKLIGHT_PWM_BITS = 8;     // Диапазон PWM: 0...255.
static const uint8_t BACKLIGHT_MIN = 35;          // Не гасим экран полностью.
static const uint8_t BACKLIGHT_MAX = 150;
static const int LDR_ADC_BRIGHT = 100;            // ADC при ярком освещении (стартовая оценка).
static const int LDR_ADC_DARK = 1300;             // ADC в темноте (стартовая оценка).
static const uint32_t LDR_SAMPLE_PERIOD_MS = 20;
static const uint32_t LDR_LOG_PERIOD_MS = 2000;
static const float LDR_FILTER_ALPHA = 0.30f;      // Чем меньше, тем плавнее фильтр.
static const uint8_t BACKLIGHT_STEP = 50;          // Максимальный шаг яркости за один цикл.

#if defined(ESP_ARDUINO_VERSION_MAJOR) && ESP_ARDUINO_VERSION_MAJOR >= 3
  // В Arduino-ESP32 3.x LEDC привязывается непосредственно к GPIO.
  static bool backlightPwmReady = false;
#else
  // В Arduino-ESP32 2.x LEDC использует отдельный номер канала.
  static const uint8_t BACKLIGHT_PWM_CHANNEL = 7;
  static bool backlightPwmReady = false;
#endif

static float ldrFiltered = -1.0f;
static uint8_t backlightCurrent = BACKLIGHT_MAX;
static uint8_t backlightTarget = BACKLIGHT_MAX;
static uint32_t lastLdrSampleAt = 0;
static uint32_t lastLdrLogAt = 0;
static int ldrRawLast = 0;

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

bool bluetoothConnected = false;
bool roomSensorOk = false;
bool boilerSensorOk = false;
bool boilerOverheat = false;
bool heatingDisabled = false;
bool systemError = true;

// Время последнего корректного пакета телеметрии от котла.
uint32_t lastBoilerPacketAt = 0;
const uint32_t BT_DATA_TIMEOUT_MS = 3500;

// Приём JSON построчно: контроллер отправляет один JSON-объект с LF.
char bluetoothRxLine[384];
uint16_t bluetoothRxLength = 0;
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

// Период обновления динамических данных экрана.
uint32_t lastScreenUpdateAt = 0;
const uint32_t SCREEN_UPDATE_MS = 500;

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

  lastBoilerPacketAt = millis();
  Serial.printf("[BT RX] Вода: ");
  if (boilerSensorOk) Serial.printf("%.1f C", boilerTemperature);
  else Serial.print("ошибка датчика котла");
  Serial.printf("; уставка воды: %.1f C; ступени: %u\n",
                boilerTarget,
                (unsigned)heatingStage[0] + (unsigned)heatingStage[1] + (unsigned)heatingStage[2]);
}

// Подключение к Bluetooth Classic SPP-серверу основного контроллера.
void maintainBluetoothConnection() {
  bool connected = SerialBT.connected();
  if (connected) {
    if (!bluetoothConnected) {
      Serial.println("[BT] Соединение с Boiler_Thermostat установлено");
      SerialBT.println("GET_STATUS");
    }
    bluetoothConnected = true;
    return;
  }

  if (bluetoothConnected) {
    Serial.println("[BT] Соединение с котлом потеряно");
  }
  bluetoothConnected = false;

  uint32_t now = millis();
  if ((uint32_t)(now - lastBluetoothAttemptAt) >= BLUETOOTH_RETRY_MS) {
    lastBluetoothAttemptAt = now;
    Serial.println("[BT] Попытка подключения к Boiler_Thermostat...");
    // В ESP32 Arduino Core 4.x connect() возвращает BTStatus.
    BTStatus result = SerialBT.connect(String(BT_SERVER_NAME));
    if (result == BTStatus::OK) {
      bluetoothConnected = true;
      Serial.println("[BT] Подключение выполнено");
      SerialBT.println("GET_STATUS");
    } else {
      Serial.printf("[BT] Подключение не выполнено, код=%d\n", (int)result);
    }
  }
}

// Читает входящий поток SPP и выделяет строки JSON по символу LF.
void processBluetoothInput() {
  while (SerialBT.available()) {
    char c = (char)SerialBT.read();
    if (c == '\n') {
      bluetoothRxLine[bluetoothRxLength] = '\0';
      processBoilerJson(bluetoothRxLine);
      bluetoothRxLength = 0;
    } else if (c != '\r') {
      if (bluetoothRxLength < sizeof(bluetoothRxLine) - 1) {
        bluetoothRxLine[bluetoothRxLength++] = c;
      } else {
        bluetoothRxLength = 0;
        Serial.println("[BT] Слишком длинная строка; буфер сброшен");
      }
    }
  }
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
  if (!bluetoothConnected || !SerialBT.connected()) {
    Serial.println("[BT TX] Уставка комнаты пока не отправлена: Bluetooth не подключён");
    return;
  }

  SerialBT.printf("SET_ROOM_TARGET=%.1f\n", roomTarget);
  Serial.printf("[BT TX] Комнатная уставка отправлена котлу: %.1f C\n",
                roomTarget);
}

// Отправляет измеренную комнатную температуру основному контроллеру.
// Передаём только достоверное значение и только при активном SPP-соединении.
// Команда заканчивается LF, как и остальные команды протокола.
// Основной контроллер v4.4 проверяет значение и контролирует свежесть данных; нагрев от комнатной температуры пока не зависит.
void sendRoomTemperatureToBoiler() {
  if (!bluetoothConnected || !SerialBT.connected()) return;
  if (!roomSensorOk || !isfinite(roomTemperature)) return;
  // Ограничиваем диапазон тем же значением, которое проверяет контроллер.
  if (roomTemperature < -40.0f || roomTemperature > 85.0f) return;

  uint32_t now = millis();
  if ((uint32_t)(now - lastRoomTempSentAt) < ROOM_TEMP_SEND_PERIOD_MS) return;

  lastRoomTempSentAt = now;
  SerialBT.printf("ROOM_TEMP=%.2f\n", roomTemperature);
  Serial.printf("[BT TX] Комнатная температура отправлена котлу: %.2f C\n",
                roomTemperature);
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

void drawHeader() {
  // Фон верхней строки.
  tft.fillRect(0, 0, SCREEN_W, HEADER_H, C_BACKGROUND);
  tft.drawFastHLine(0, HEADER_H - 1, SCREEN_W, C_BORDER);

  // Заголовок интерфейса.
  tft.setTextSize(2);
  tft.setTextColor(C_TEXT);
  tft.setCursor(10, 10);
  tft.print("ROOM THERMOSTAT");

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

// Обновляет только динамические области экрана, не меняя геометрию UI.
void drawDynamicData() {
  // Текущая температура комнаты: прежняя область цифр очищается.
  tft.fillRect(ROOM_X + 12, ROOM_Y + 43, 170, 58, C_PANEL);
  tft.setTextSize(5);
  tft.setTextColor(C_TEXT);
  tft.setCursor(ROOM_X + 14, ROOM_Y + 48);
  if (roomSensorOk) tft.print(roomTemperature, 1);
  else tft.print("--.-");
  tft.setTextSize(2);
  tft.setCursor(ROOM_X + 150, ROOM_Y + 67);
  tft.print("C");

  // Обновляем только прежнюю область цифр комнатной уставки.
  // Координаты, размеры и шрифт полностью совпадают с drawRoomPanel().
  tft.fillRect(ROOM_X + 208, ROOM_Y + 34, 88, 25, C_PANEL);
  tft.setTextSize(3);
  tft.setTextColor(C_VALUE);
  tft.setCursor(ROOM_X + 211, ROOM_Y + 34);
  tft.print(roomTarget, 1);

  // Температура воды и её уставка из основного контроллера.
  tft.fillRect(BOILER_X + 10, BOILER_Y + 32, 145, 35, C_PANEL);
  tft.setTextSize(4);
  tft.setTextColor(C_TEXT);
  tft.setCursor(BOILER_X + 14, BOILER_Y + 37);
  if (boilerSensorOk) tft.print(boilerTemperature, 1);
  else tft.print("--.-");
  tft.setTextSize(2);
  tft.setCursor(BOILER_X + 112, BOILER_Y + 43);
  tft.print("C");

  tft.fillRect(BOILER_X + 12, BOILER_Y + 56, 145, 12, C_PANEL);
  tft.setTextSize(1);
  tft.setTextColor(C_MUTED);
  tft.setCursor(BOILER_X + 14, BOILER_Y + 59);
  tft.print("Target: ");
  tft.setTextColor(C_TEXT);
  if (isfinite(boilerTarget)) tft.print(boilerTarget, 1);
  else tft.print("--.-");
  tft.print(" C");

  drawHeatingStages();
  drawBluetoothStatus();
  drawSystemStatus();
}

// ====================================================================
// 12. ПОЛНАЯ ОТРИСОВКА ИНТЕРФЕЙСА
// ====================================================================

void drawInterface() {
  // Полная перерисовка применяется при изменении уставки или состояния.
  // В дальнейшем можно перейти на частичное обновление отдельных областей.
  tft.fillScreen(C_BACKGROUND);

  drawHeader();
  drawRoomPanel();
  drawBoilerPanel();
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

  // Нажата кнопка уменьшения комнатной уставки.
  if (pointInRect(x, y, BTN_MINUS_X, BTN_Y, BTN_W, BTN_H)) {
    roomTarget -= ROOM_TARGET_STEP;

    if (roomTarget < ROOM_TARGET_MIN) {
      roomTarget = ROOM_TARGET_MIN;
    }

    Serial.print("[UI] Уставка комнаты уменьшена: ");
    Serial.println(roomTarget, 1);

    sendRoomTargetToBoiler(); // Котёл проверит значение и сохранит его в своей NVS.
    drawInterface();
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
    drawInterface();
    return;
  }
}

// ====================================================================
// 14A. АВТОМАТИЧЕСКАЯ РЕГУЛИРОВКА ЯРКОСТИ ПОДСВЕТКИ
// ====================================================================

// Запуск PWM. Используем совместимые вызовы для Arduino-ESP32 2.x и 3.x.
void initBacklightPwm() {
  pinMode(LIGHT_SENSOR_PIN, INPUT);
  analogReadResolution(12);

#if defined(ESP_ARDUINO_VERSION_MAJOR) && ESP_ARDUINO_VERSION_MAJOR >= 3
  backlightPwmReady = ledcAttach(TFT_BL_PIN, BACKLIGHT_PWM_FREQ, BACKLIGHT_PWM_BITS);
  if (backlightPwmReady) {
    ledcWrite(TFT_BL_PIN, BACKLIGHT_MAX);
  }
#else
  backlightPwmReady = (ledcSetup(BACKLIGHT_PWM_CHANNEL,
                                 BACKLIGHT_PWM_FREQ,
                                 BACKLIGHT_PWM_BITS) > 0);
  if (backlightPwmReady) {
    ledcAttachPin(TFT_BL_PIN, BACKLIGHT_PWM_CHANNEL);
    ledcWrite(BACKLIGHT_PWM_CHANNEL, BACKLIGHT_MAX);
  }
#endif

  if (!backlightPwmReady) {
    // Если PWM не удалось запустить, оставляем подсветку включённой
    // на полной яркости — экран останется работоспособным.
    pinMode(TFT_BL_PIN, OUTPUT);
    digitalWrite(TFT_BL_PIN, HIGH);
    Serial.println("[AUTO-BRIGHTNESS] ERROR: PWM unavailable; fixed full brightness.");
  } else {
    Serial.println("[AUTO-BRIGHTNESS] PWM initialized on GPIO21.");
  }
}

// Устанавливает новое значение PWM без изменения параметров дисплея.
void setBacklightPwm(uint8_t value) {
  if (!backlightPwmReady) return;
#if defined(ESP_ARDUINO_VERSION_MAJOR) && ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcWrite(TFT_BL_PIN, value);
#else
  ledcWrite(BACKLIGHT_PWM_CHANNEL, value);
#endif
}

// Периодически измеряет освещённость и плавно меняет яркость подсветки.
void processAutomaticBrightness() {
  if (!backlightPwmReady) return;

  const uint32_t now = millis();
  if ((uint32_t)(now - lastLdrSampleAt) >= LDR_SAMPLE_PERIOD_MS) {
    lastLdrSampleAt = now;
    ldrRawLast = analogRead(LIGHT_SENSOR_PIN);

    // Первое измерение задаёт исходное значение фильтра.
    if (ldrFiltered < 0.0f) {
      ldrFiltered = (float)ldrRawLast;
    } else {
      ldrFiltered += LDR_FILTER_ALPHA * ((float)ldrRawLast - ldrFiltered);
    }

    // На типовой плате ADC растёт при уменьшении освещённости:
    // ярко -> высокий PWM, темно -> минимальный PWM.
    float darkness = (ldrFiltered - (float)LDR_ADC_BRIGHT) /
                     (float)(LDR_ADC_DARK - LDR_ADC_BRIGHT);
    if (darkness < 0.0f) darkness = 0.0f;
    if (darkness > 1.0f) darkness = 1.0f;

    const float pwmRange = (float)(BACKLIGHT_MAX - BACKLIGHT_MIN);
    backlightTarget = (uint8_t)(BACKLIGHT_MAX - darkness * pwmRange + 0.5f);
    if (backlightTarget < BACKLIGHT_MIN) backlightTarget = BACKLIGHT_MIN;
    if (backlightTarget > BACKLIGHT_MAX) backlightTarget = BACKLIGHT_MAX;
  }

  // Ограничиваем скорость изменения PWM, чтобы не было заметных скачков.
  if (backlightCurrent < backlightTarget) {
    const uint16_t next = (uint16_t)backlightCurrent + BACKLIGHT_STEP;
    backlightCurrent = (next > backlightTarget) ? backlightTarget : (uint8_t)next;
    setBacklightPwm(backlightCurrent);
  } else if (backlightCurrent > backlightTarget) {
    const int16_t next = (int16_t)backlightCurrent - BACKLIGHT_STEP;
    backlightCurrent = (next < backlightTarget) ? backlightTarget : (uint8_t)next;
    setBacklightPwm(backlightCurrent);
  }

  // Диагностика не чаще одного раза в 2 секунды.
  if ((uint32_t)(now - lastLdrLogAt) >= LDR_LOG_PERIOD_MS) {
    lastLdrLogAt = now;
    Serial.printf("[AUTO-BRIGHTNESS] ADC=%d filtered=%.1f target=%u current=%u/255\n",
                  ldrRawLast, ldrFiltered, backlightTarget, backlightCurrent);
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
  Serial.println("CYD ROOM THERMOSTAT - AUTO BRIGHTNESS + BLUETOOTH v1.8");
  Serial.println("Board: ESP32-2432S028");
  Serial.println("LCD: ST7789");
  Serial.println("Touch: XPT2046");
  Serial.println("==============================================");

  // Запускаем PWM подсветки и автоматическую регулировку по фоторезистору.
  // До первого измерения экран включается на полной яркости.
  initBacklightPwm();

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
  if (!SerialBT.begin("CYD_Room_Thermostat", true)) {
    Serial.println("[BT] Не удалось запустить Bluetooth-клиент");
  } else {
    Serial.println("[BT] Клиент запущен; сервер: Boiler_Thermostat; PIN: 2468");
    lastBluetoothAttemptAt = millis() - BLUETOOTH_RETRY_MS;
  }

  // Рисуем начальный экран.
  drawInterface();

  Serial.println("[BOOT] Интерфейс комнатного термостата готов.");
}

// ====================================================================
// 16. ОСНОВНОЙ ЦИКЛ
// ====================================================================

void loop() {
  // Все задачи выполняются без длительных delay(), чтобы не задерживать BT.
  processTouch();
  processAutomaticBrightness();
  processRoomSensor();
  maintainBluetoothConnection();
  if (bluetoothConnected) processBluetoothInput();
  sendRoomTemperatureToBoiler();

  uint32_t now = millis();
  if ((uint32_t)(now - lastScreenUpdateAt) >= SCREEN_UPDATE_MS) {
    lastScreenUpdateAt = now;
    updateSystemStatus();
    drawDynamicData();
  }

  delay(5);
}
