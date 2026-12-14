/*
  AquaSense - Automatic Fish Feeder and Monitor (ESP32)

  Combines your test sketches (pH, turbidity, DS18B20, water level, keypad, LCD,
  DS3231) with your Firebase connection sketch (anonymous sign-in, pairing code,
  sensorData, schedules, events), plus the MG996R feeder servo and the pump.

  Libraries:
    Keypad, LiquidCrystal_I2C, RTClib, OneWire, DallasTemperature, ESP32Servo,
    ArduinoJson (7.x), "Firebase ESP Client" (Mobizt), DFRobot_ESP_PH (DFRobot)

  PIN MAP
    GPIO 21/22  I2C SDA/SCL   (LCD 0x27 + DS3231)
    GPIO 4      DS18B20 data   (4.7k pull-up)
    GPIO 34     pH sensor
    GPIO 35     turbidity sensor (through your 5:1 divider)
    GPIO 36     water level sensor   <-- MOVED from 34 (pH already uses 34)
    GPIO 18     MG996R servo signal  (NEW)
    GPIO 19     MOSFET module signal (NEW)
    Keypad rows 32,33,25,26 / cols 27,14,13,15 (unchanged)

  KEYPAD
    Clock screen:  A = settings menu, B = live readings, D = back to clock
    Settings menu: A = next item, B = previous item, 0-9 = type value,
                   C = decimal point, * = backspace, # = save, D = exit

  ARCHITECTURE
    Core 1 (loop):  sensors, keypad, LCD, RTC, feeder servo, pump
    Core 0 (task):  WiFi, Firebase, pairing, schedules, NTP
    The device keeps feeding from its saved schedule even if WiFi is down.
*/

#include <Arduino.h>
#include <Wire.h>
#include <WiFi.h>
#include <Preferences.h>
#include <EEPROM.h>
#include <time.h>
#include <ArduinoJson.h>
#include <Firebase_ESP_Client.h>
#include <addons/TokenHelper.h>
#include <Keypad.h>
#include <LiquidCrystal_I2C.h>
#include <RTClib.h>
#include <OneWire.h>
#include <DallasTemperature.h>
#include <ESP32Servo.h>
#include "DFRobot_ESP_PH.h"

// ============================================================
//  USER SETTINGS  (edit these)
// ============================================================
#define WIFI_SSID      "Maeve"
#define WIFI_PASSWORD  "eeeiillprxyz_Zy4"
#define API_KEY        "AIzaSyDzasBGzoCfyRifdyk4zsmVKEZplDymgIE"
#define DATABASE_URL   "https://tank-monitor-11ee7-default-rtdb.asia-southeast1.firebasedatabase.app"
// Exactly 6 characters, capital letters A-Z and digits 0-9 only.
#define PAIRING_CODE   "AQUA01"

const long GMT_OFFSET_SEC = 8 * 3600;   // Philippine time, UTC+8

// Default sensor ranges (editable from the keypad, saved to flash)
const float DEF_PH_MIN    = 6.5f;
const float DEF_PH_MAX    = 8.5f;
const float DEF_TEMP_MIN  = 24.0f;
const float DEF_TEMP_MAX  = 30.0f;
const float DEF_TURB_MAX  = 50.0f;   // NTU
const int   DEF_LEVEL_THR = 2000;    // raw ADC; above this = WET

// Feeder
const int      SERVO_CLOSED_ANGLE = 0;
const int      SERVO_OPEN_ANGLE   = 90;
const uint32_t FEED_HOLD_MS       = 3000;   // stay at 90 degrees for 3 s

// Pump safety: if pH never reaches the range, stop after this long and wait.
const uint32_t PUMP_MAX_RUN_MS  = 120000UL;  // 2 min
const uint32_t PUMP_COOLDOWN_MS = 300000UL;  // 5 min
#define PUMP_ACTIVE_HIGH true                // false if your MOSFET module is active LOW

// Firebase timing
const uint32_t PUBLISH_INTERVAL_MS   = 3000;    // dashboard marks offline after 10 s
const uint32_t SCHEDULE_INTERVAL_MS  = 10000;
const uint32_t HARDWARE_INTERVAL_MS  = 30000;

// ============================================================
//  PINS
// ============================================================
#define SDA_PIN        21
#define SCL_PIN        22
#define ONE_WIRE_PIN   4
#define PH_PIN         34
#define TURB_PIN       35
#define LEVEL_PIN      2
#define SERVO_PIN      18
#define PUMP_PIN       19

// Turbidity calibration (from your turbidity sketch)
const float TURB_DIVIDER = 5.0f;
const float TURB_A       = -1000.0f;
const float TURB_B       = 2880.0f;

// ============================================================
//  HARDWARE OBJECTS
// ============================================================
const byte ROWS = 4, COLS = 4;
char keys[ROWS][COLS] = {
  {'1', '4', '7', '*'},
  {'2', '5', '8', '0'},
  {'3', '6', '9', '#'},
  {'A', 'B', 'C', 'D'}
};
byte rowPins[ROWS] = {32, 33, 25, 26};
byte colPins[COLS] = {27, 14, 13, 15};
Keypad keypad = Keypad(makeKeymap(keys), rowPins, colPins, ROWS, COLS);

LiquidCrystal_I2C lcd(0x27, 16, 2);
RTC_DS3231 rtc;
OneWire oneWire(ONE_WIRE_PIN);
DallasTemperature tempSensor(&oneWire);
DeviceAddress tempAddr;
bool tempAddrFound = false;
DFRobot_ESP_PH ph;
Servo feederServo;

Preferences cfgPrefs;     // sensor ranges      (core 1)
Preferences idPrefs;      // device id + tokens (core 0)  namespace kept from your sketch
Preferences schedPrefs;   // cached schedule    (core 0 writes, setup reads)

// ============================================================
//  SHARED STATE  (core 1 = sensors/UI, core 0 = WiFi/Firebase)
// ============================================================
struct Ranges {
  float phMin, phMax, tempMin, tempMax, turbMax;
  int levelThr;
};
struct Readings {
  float ph, temp, turb;
  int levelRaw;
  bool phValid, tempValid, turbValid, wet;
};
struct FeedTime { uint8_t h, m; };

const int MAX_FEEDS = 12;
portMUX_TYPE mux = portMUX_INITIALIZER_UNLOCKED;

Ranges   G;
Readings R = {0, 0, 0, 0, false, false, false, false};
volatile bool gPump = false;
volatile bool gPumpFault = false;
volatile bool gWifi = false;
volatile bool gPaired = false;
volatile bool gCodeReady = false;     // pairing code is published and can be shown
volatile bool gFeedLogPending = false;
volatile bool gRtcOk = false, gLcdOk = false;
volatile bool gFeeding = false;
char gFeedMsg[40] = "";
FeedTime gSched[MAX_FEEDS];
volatile uint8_t gSchedCount = 0;
struct NtpFix { bool pending; uint16_t y; uint8_t mo, d, h, mi, s; } gNtp = {false, 0, 0, 0, 0, 0, 0};

// pH library globals
float phVoltage = 0;
float phTempComp = 25.0f;

// ============================================================
//  SETTINGS + SCHEDULE CACHE (flash)
// ============================================================
void loadRanges() {
  cfgPrefs.begin("ranges", true);
  G.phMin    = cfgPrefs.getFloat("phMin", DEF_PH_MIN);
  G.phMax    = cfgPrefs.getFloat("phMax", DEF_PH_MAX);
  G.tempMin  = cfgPrefs.getFloat("tMin", DEF_TEMP_MIN);
  G.tempMax  = cfgPrefs.getFloat("tMax", DEF_TEMP_MAX);
  G.turbMax  = cfgPrefs.getFloat("turbMax", DEF_TURB_MAX);
  G.levelThr = cfgPrefs.getInt("lvlThr", DEF_LEVEL_THR);
  cfgPrefs.end();
}

void saveRanges() {
  cfgPrefs.begin("ranges", false);
  cfgPrefs.putFloat("phMin", G.phMin);
  cfgPrefs.putFloat("phMax", G.phMax);
  cfgPrefs.putFloat("tMin", G.tempMin);
  cfgPrefs.putFloat("tMax", G.tempMax);
  cfgPrefs.putFloat("turbMax", G.turbMax);
  cfgPrefs.putInt("lvlThr", G.levelThr);
  cfgPrefs.end();
}

void loadScheduleFromFlash() {
  schedPrefs.begin("sched", true);
  uint8_t n = schedPrefs.getUChar("n", 0);
  if (n > MAX_FEEDS) n = 0;
  if (n > 0) schedPrefs.getBytes("t", gSched, n * sizeof(FeedTime));
  gSchedCount = n;
  schedPrefs.end();
}

// ============================================================
//  SENSORS (non-blocking, one sample every 10 ms, 1 s window)
// ============================================================
void updateTemperature() {
  static uint32_t t0 = 0;
  static bool requested = false;
  if (!tempAddrFound) {
    portENTER_CRITICAL(&mux); R.tempValid = false; portEXIT_CRITICAL(&mux);
    return;
  }
  if (!requested) {
    tempSensor.requestTemperatures();
    t0 = millis();
    requested = true;
    return;
  }
  if (millis() - t0 >= 800) {
    float c = tempSensor.getTempC(tempAddr);
    bool ok = (c != DEVICE_DISCONNECTED_C) && c > -20 && c < 80;
    portENTER_CRITICAL(&mux);
    R.tempValid = ok;
    if (ok) R.temp = c;
    portEXIT_CRITICAL(&mux);
    phTempComp = ok ? c : 25.0f;
    requested = false;
  }
}

void sampleSensors() {
  static uint32_t last = 0, n = 0;
  static uint32_t phSum = 0, turbMvSum = 0, lvlSum = 0;

  if (millis() - last < 10) return;
  last = millis();

  phSum     += analogRead(PH_PIN);
  turbMvSum += analogReadMilliVolts(TURB_PIN);
  lvlSum    += analogRead(LEVEL_PIN);

  if (++n < 100) return;   // 100 samples = about 1 second

  float rawPh = phSum / (float)n;
  phVoltage = rawPh / 4096.0f * 3300.0f;           // same conversion as your pH sketch
  float p = ph.readPH(phVoltage, phTempComp);

  float pinV    = (turbMvSum / (float)n) / 1000.0f;
  float sensorV = pinV * TURB_DIVIDER;
  float ntu     = TURB_A * sensorV + TURB_B;
  if (ntu < 0) ntu = 0;
  bool turbOk = (pinV <= 3.3f) && (sensorV <= 5.0f);

  int lvl = lvlSum / n;

  portENTER_CRITICAL(&mux);
  R.ph = p;
  R.phValid = !isnan(p) && p >= 0.0f && p <= 14.0f;
  R.turb = ntu;
  R.turbValid = turbOk;
  R.levelRaw = lvl;
  R.wet = lvl > G.levelThr;
  portEXIT_CRITICAL(&mux);

  Serial.printf("pH %.2f (%.0f mV) | Temp %.2f C | Turb %.1f NTU | Level %d (%s) | Pump %s\n",
                R.ph, phVoltage, R.temp, R.turb, R.levelRaw,
                R.wet ? "WET" : "DRY", gPump ? "ON" : "off");

  phSum = turbMvSum = lvlSum = 0;
  n = 0;
}

// ============================================================
//  PUMP: runs until pH is inside [phMin, phMax]
// ============================================================
void pumpWrite(bool on) {
  digitalWrite(PUMP_PIN, (on == PUMP_ACTIVE_HIGH) ? HIGH : LOW);
  gPump = on;
}

void updatePump() {
  static uint32_t startMs = 0, cooldownUntil = 0;
  uint32_t now = millis();

  Readings r; Ranges g;
  portENTER_CRITICAL(&mux); r = R; g = G; portEXIT_CRITICAL(&mux);

  if (!r.phValid) {                // never run the pump on a bad reading
    if (gPump) pumpWrite(false);
    return;
  }

  bool inRange = (r.ph >= g.phMin && r.ph <= g.phMax);

  if (!gPump) {
    if (!inRange && now >= cooldownUntil) {
      pumpWrite(true);
      startMs = now;
      gPumpFault = false;
    }
  } else {
    if (inRange) {
      pumpWrite(false);
    } else if (now - startMs >= PUMP_MAX_RUN_MS) {
      pumpWrite(false);            // safety stop, pH never came into range
      cooldownUntil = now + PUMP_COOLDOWN_MS;
      gPumpFault = true;
      Serial.println("PUMP SAFETY STOP: pH did not reach range in time.");
    }
  }
}

// ============================================================
//  FEEDER (servo 0 -> 90 for 3 s -> 0)
// ============================================================
enum FeedState { F_IDLE, F_OPEN, F_RETURN };
FeedState feedState = F_IDLE;
uint32_t feedT0 = 0;

void startFeed() {
  if (feedState != F_IDLE) return;
  feederServo.attach(SERVO_PIN, 500, 2400);
  feederServo.write(SERVO_OPEN_ANGLE);
  feedState = F_OPEN;
  feedT0 = millis();
  gFeeding = true;

  char hm[40];
  snprintf(hm, sizeof(hm), "Fish fed at %02d:%02d", rtc.now().hour(), rtc.now().minute());
  portENTER_CRITICAL(&mux);
  strncpy(gFeedMsg, hm, sizeof(gFeedMsg) - 1);
  gFeedMsg[sizeof(gFeedMsg) - 1] = 0;
  gFeedLogPending = true;
  portEXIT_CRITICAL(&mux);
  Serial.println("FEEDING: servo open");
}

void updateFeeder() {
  if (feedState == F_OPEN && millis() - feedT0 >= FEED_HOLD_MS) {
    feederServo.write(SERVO_CLOSED_ANGLE);
    feedState = F_RETURN;
    feedT0 = millis();
  } else if (feedState == F_RETURN && millis() - feedT0 >= 800) {
    feederServo.detach();          // stops servo buzzing/heating
    feedState = F_IDLE;
    gFeeding = false;
    Serial.println("FEEDING: done");
  }
}

// ============================================================
//  CLOCK + SCHEDULE
// ============================================================
DateTime nowDt(2000, 1, 1, 0, 0, 0);

void updateClockAndSchedule() {
  static uint32_t last = 0;
  static uint32_t lastFeedKey = 0;
  if (millis() - last < 250) return;
  last = millis();

  nowDt = rtc.now();

  // apply a pending NTP fix to the RTC (done here so I2C stays on one core)
  NtpFix fix;
  portENTER_CRITICAL(&mux); fix = gNtp; gNtp.pending = false; portEXIT_CRITICAL(&mux);
  if (fix.pending) {
    DateTime ntp(fix.y, fix.mo, fix.d, fix.h, fix.mi, fix.s);
    long diff = (long)ntp.unixtime() - (long)nowDt.unixtime();
    if (abs(diff) > 2) {
      rtc.adjust(ntp);
      nowDt = rtc.now();
      Serial.println("RTC synced from NTP");
    }
  }

  FeedTime sched[MAX_FEEDS];
  uint8_t count;
  portENTER_CRITICAL(&mux);
  count = gSchedCount;
  for (uint8_t i = 0; i < count; i++) sched[i] = gSched[i];
  portEXIT_CRITICAL(&mux);

  uint32_t key = nowDt.unixtime() / 60;
  for (uint8_t i = 0; i < count; i++) {
    if (sched[i].h == nowDt.hour() && sched[i].m == nowDt.minute() && key != lastFeedKey) {
      lastFeedKey = key;
      startFeed();
      break;
    }
  }
}

// ============================================================
//  LCD + KEYPAD UI
// ============================================================
enum Screen { SCR_CLOCK, SCR_READINGS, SCR_MENU };
Screen screen = SCR_CLOCK;
uint32_t lastKeyMs = 0, helpUntil = 0, msgUntil = 0;
String msg0, msg1, inputBuf;
int menuIdx = 0;

const int MENU_COUNT = 6;
const char* ITEM_NAMES[MENU_COUNT] = {"pH Min", "pH Max", "Temp Min", "Temp Max", "Turb Max", "Level Thr"};
const int ITEM_DEC[MENU_COUNT]     = {2, 2, 1, 1, 0, 0};

float getItem(int i) {
  switch (i) {
    case 0: return G.phMin;
    case 1: return G.phMax;
    case 2: return G.tempMin;
    case 3: return G.tempMax;
    case 4: return G.turbMax;
    default: return (float)G.levelThr;
  }
}

bool applyItem(int i, float v, const char** err) {
  *err = "";
  switch (i) {
    case 0: if (v < 0 || v >= G.phMax)     { *err = "Must be < pH Max"; return false; } break;
    case 1: if (v > 14 || v <= G.phMin)    { *err = "Must be > pH Min"; return false; } break;
    case 2: if (v < 0 || v >= G.tempMax)   { *err = "Must be < TempMax"; return false; } break;
    case 3: if (v > 50 || v <= G.tempMin)  { *err = "Must be > TempMin"; return false; } break;
    case 4: if (v <= 0 || v > 3000)        { *err = "Range 1-3000"; return false; } break;
    default: if (v < 0 || v > 4095)        { *err = "Range 0-4095"; return false; } break;
  }
  portENTER_CRITICAL(&mux);
  switch (i) {
    case 0: G.phMin = v; break;
    case 1: G.phMax = v; break;
    case 2: G.tempMin = v; break;
    case 3: G.tempMax = v; break;
    case 4: G.turbMax = v; break;
    default: G.levelThr = (int)v; break;
  }
  portEXIT_CRITICAL(&mux);
  saveRanges();
  return true;
}

void showMsg(const String& a, const String& b, uint32_t ms) {
  msg0 = a; msg1 = b; msgUntil = millis() + ms;
}

void lcdLine(uint8_t row, const char* s) {
  char buf[20];
  snprintf(buf, sizeof(buf), "%-16.16s", s);
  lcd.setCursor(0, row);
  lcd.print(buf);
}

void handleKey(char k) {
  lastKeyMs = millis();

  if (screen != SCR_MENU) {
    if (k == 'A') {
      screen = SCR_MENU; menuIdx = 0; inputBuf = ""; helpUntil = millis() + 2000;
    } else if (k == 'B') {
      screen = SCR_READINGS;
    } else if (k == 'D') {
      screen = SCR_CLOCK;
    }
    return;
  }

  if (k >= '0' && k <= '9') {
    if (inputBuf.length() < 7) inputBuf += k;
  } else if (k == 'C') {
    if (inputBuf.indexOf('.') < 0 && inputBuf.length() < 6) inputBuf += (inputBuf.length() ? "." : "0.");
  } else if (k == '*') {
    if (inputBuf.length()) inputBuf.remove(inputBuf.length() - 1);
  } else if (k == 'A') {
    menuIdx = (menuIdx + 1) % MENU_COUNT; inputBuf = "";
  } else if (k == 'B') {
    menuIdx = (menuIdx + MENU_COUNT - 1) % MENU_COUNT; inputBuf = "";
  } else if (k == 'D') {
    screen = SCR_CLOCK; inputBuf = "";
  } else if (k == '#') {
    if (!inputBuf.length()) {
      showMsg("Nothing entered", "Type a value", 1200);
    } else {
      const char* err;
      if (applyItem(menuIdx, inputBuf.toFloat(), &err)) {
        showMsg("Saved!", String(ITEM_NAMES[menuIdx]) + " updated", 1200);
        inputBuf = "";
      } else {
        showMsg("Invalid value", err, 1800);
      }
    }
  }
}

void updateLcd() {
  static uint32_t last = 0;
  uint32_t ms = millis();
  if (ms - last < 200) return;
  last = ms;

  // idle timeouts
  if (screen == SCR_MENU && ms - lastKeyMs > 30000) screen = SCR_CLOCK;
  if (screen == SCR_READINGS && ms - lastKeyMs > 10000) screen = SCR_CLOCK;

  if (msgUntil > ms) {
    lcdLine(0, msg0.c_str());
    lcdLine(1, msg1.c_str());
    return;
  }

  Readings r; Ranges g;
  portENTER_CRITICAL(&mux); r = R; g = G; portEXIT_CRITICAL(&mux);
  char a[24], b[24];

  if (screen == SCR_CLOCK) {
    // While unpaired, alternate between the pairing code and the clock
    if (!gPaired && gCodeReady && ((ms / 3000) % 2 == 0)) {
      lcdLine(0, "Pair code:");
      lcdLine(1, PAIRING_CODE);
      return;
    }
    static const char* days[] = {"Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat"};
    static const char* mons[] = {"Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};
    snprintf(a, sizeof(a), "%s %02d %s %04d", days[nowDt.dayOfTheWeek()], nowDt.day(),
             mons[nowDt.month() - 1], nowDt.year());
    bool alert = (r.phValid && (r.ph < g.phMin || r.ph > g.phMax)) ||
                 (r.tempValid && (r.temp < g.tempMin || r.temp > g.tempMax)) ||
                 (r.turbValid && r.turb > g.turbMax) || !r.wet;
    snprintf(b, sizeof(b), "%02d:%02d:%02d %s %c%c", nowDt.hour(), nowDt.minute(), nowDt.second(),
             gWifi ? "WiFi" : "noWF", gPump ? 'P' : ' ', alert ? '!' : ' ');
    lcdLine(0, a); lcdLine(1, b);

  } else if (screen == SCR_READINGS) {
    if (r.phValid) snprintf(a, sizeof(a), "pH:%.2f", r.ph); else snprintf(a, sizeof(a), "pH:--");
    char t[12];
    if (r.tempValid) snprintf(t, sizeof(t), "T:%.1fC", r.temp); else snprintf(t, sizeof(t), "T:--");
    char row0[24]; snprintf(row0, sizeof(row0), "%s %s", a, t);
    snprintf(b, sizeof(b), "Tb:%.0f Lv:%s", r.turb, r.wet ? "WET" : "DRY");
    lcdLine(0, row0); lcdLine(1, b);

  } else {  // menu
    if (ms < helpUntil) {
      lcdLine(0, "A/B Item *=Del");
      lcdLine(1, "C=. #=Sav D=Exit");
    } else {
      snprintf(a, sizeof(a), "%s (%s)", ITEM_NAMES[menuIdx], String(getItem(menuIdx), ITEM_DEC[menuIdx]).c_str());
      snprintf(b, sizeof(b), "New:%s_", inputBuf.c_str());
      lcdLine(0, a); lcdLine(1, b);
    }
  }
}

// ============================================================
//  FIREBASE (runs on core 0 only)
// ============================================================
FirebaseData fbdo;
FirebaseAuth auth;
FirebaseConfig config;

String deviceId, deviceUid, base, pairCode;
bool codePublished = false;
unsigned long tPublish = 0, tSchedules = 0, tOwnerCheck = 0, tCodeTry = 0, tPrint = 0, tHw = 0;

String makeId() {
  String id;
  for (int i = 0; i < 4; i++) { char b[9]; sprintf(b, "%08x", esp_random()); id += b; }
  return id;  // 32 hex characters, stored once in flash
}

// 1 = has owner, 0 = no owner, -1 = could not read
int ownerState() {
  if (!Firebase.RTDB.get(&fbdo, base + "owner")) return -1;
  return (fbdo.dataType() == "string" && fbdo.stringData().length() > 0) ? 1 : 0;
}

void printPairingCode() {
  Serial.println();
  Serial.println("==============================");
  Serial.println("  PAIRING CODE:  " + pairCode);
  Serial.println("  Enter it in the dashboard");
  Serial.println("==============================");
}

// Publishes the static code so the dashboard can find this device.
void openPairing() {
  tCodeTry = millis();
  FirebaseJson j;
  j.set("deviceId", deviceId);
  j.set("deviceUid", deviceUid.c_str());
  Firebase.RTDB.setBool(&fbdo, base + "pairingOpen", true);
  codePublished = Firebase.RTDB.setJSON(&fbdo, "pairingCodes/" + pairCode, &j);
  gCodeReady = codePublished;
  if (codePublished) printPairingCode();
  else Serial.println("Pairing write failed: " + fbdo.errorReason());  // retried from loop
}

void closePairing() {
  Firebase.RTDB.deleteNode(&fbdo, "pairingCodes/" + pairCode);
  Firebase.RTDB.setBool(&fbdo, base + "pairingOpen", false);
  codePublished = false;
  gCodeReady = false;
}

float round2(float v) { return roundf(v * 100.0f) / 100.0f; }

void publishReadings() {
  Readings r;
  portENTER_CRITICAL(&mux); r = R; portEXIT_CRITICAL(&mux);

  FirebaseJson s;
  // Invalid readings (sensor unplugged / out of range) are left out, not faked
  if (r.phValid)   s.set("ph", round2(r.ph));
  if (r.tempValid) s.set("temperature", round2(r.temp));
  if (r.turbValid) s.set("turbidity", round2(r.turb));
  s.set("waterLevel", r.wet ? "WET" : "DRY");
  s.set("waterLevelRaw", r.levelRaw);
  s.set("pumpOn", (bool)gPump);
  s.set("pumpFault", (bool)gPumpFault);

  if (!Firebase.RTDB.updateNode(&fbdo, base + "sensorData", &s)) {
    Serial.println("sensorData: " + fbdo.errorReason());
    return;
  }
  // Server time in epoch milliseconds, which is what the dashboard expects.
  Firebase.RTDB.setTimestamp(&fbdo, base + "sensorData/lastUpdated");
  Serial.println("[OK] Readings sent to Firebase");

  if (tHw != 0 && millis() - tHw < HARDWARE_INTERVAL_MS) return;
  tHw = millis();
  FirebaseJson h;
  h.set("controller", "Online");
  h.set("wifi", "Connected");
  h.set("feeder", "Working");
  h.set("rtc", gRtcOk ? "Online" : "Offline");
  h.set("lcd", gLcdOk ? "Online" : "Offline");
  h.set("keypad", "Online");
  Firebase.RTDB.setJSON(&fbdo, base + "hardwareStatus", &h);
}

// "08:00 AM", "8:00 PM" or "18:30"
bool parseHM(const char* s, uint8_t& h, uint8_t& m) {
  int hh, mm;
  if (!s || sscanf(s, "%d:%d", &hh, &mm) != 2) return false;
  if (strstr(s, "PM") || strstr(s, "pm")) { if (hh < 12) hh += 12; }
  else if (strstr(s, "AM") || strstr(s, "am")) { if (hh == 12) hh = 0; }
  if (hh < 0 || hh > 23 || mm < 0 || mm > 59) return false;
  h = hh; m = mm;
  return true;
}

void storeSchedule(const FeedTime* tmp, uint8_t n) {
  bool changed;
  portENTER_CRITICAL(&mux);
  changed = (n != gSchedCount) || (n && memcmp(tmp, gSched, n * sizeof(FeedTime)) != 0);
  if (changed) {
    for (uint8_t i = 0; i < n; i++) gSched[i] = tmp[i];
    gSchedCount = n;
  }
  portEXIT_CRITICAL(&mux);

  if (changed) {   // cache in flash so feeding still works after a reboot without WiFi
    schedPrefs.begin("sched", false);
    schedPrefs.putUChar("n", n);
    if (n) schedPrefs.putBytes("t", tmp, n * sizeof(FeedTime));
    schedPrefs.end();
    Serial.printf("Schedule updated: %u feeding time(s)\n", n);
  }
}

void readSchedules() {
  if (!Firebase.RTDB.get(&fbdo, base + "schedules")) return;   // network error: keep current schedule

  FeedTime tmp[MAX_FEEDS];
  uint8_t n = 0;

  if (fbdo.dataType() == "json") {
    JsonDocument d;
    if (deserializeJson(d, fbdo.jsonString())) return;
    for (JsonPair kv : d.as<JsonObject>()) {
      JsonObject item = kv.value().as<JsonObject>();
      if (item.isNull() || n >= MAX_FEEDS) continue;
      const char* t = item["time"] | (const char*)nullptr;
      bool enabled = item["enabled"] | true;
      uint8_t h, m;
      if (enabled && parseHM(t, h, m)) { tmp[n].h = h; tmp[n].m = m; n++; }
      Serial.printf("Schedule %s  %s  enabled=%d\n", kv.key().c_str(), t ? t : "?", enabled);
    }
  }
  storeSchedule(tmp, n);   // also handles "no schedules" (n = 0)
}

void logFeed(const char* message) {
  FirebaseJson j;
  j.set("type", "feed");
  j.set("message", message);
  if (Firebase.RTDB.pushJSON(&fbdo, base + "events", &j)) {
    Firebase.RTDB.setTimestamp(&fbdo, base + "events/" + fbdo.pushName() + "/timestamp");
  }
}

// First boot: anonymous Firebase identity saved in flash. Later boots reuse it.
void signIn() {
  String idTok = idPrefs.getString("idtok", "");
  String refTok = idPrefs.getString("reftok", "");
  bool returning = refTok.length() > 0;

  if (returning) {
    Firebase.setIdToken(&config, idTok.c_str(), 3600, refTok.c_str());
  } else if (!Firebase.signUp(&config, &auth, "", "")) {
    Serial.println("[FAIL] Firebase anonymous sign-up failed: " + String(config.signer.signupError.message.c_str()));
  }
  Firebase.begin(&config, &auth);

  unsigned long t0 = millis(), tMsg = 0;
  while (!Firebase.ready()) {
    delay(200);
    if (millis() - tMsg > 10000) {
      tMsg = millis();
      Serial.println(returning ? "Waiting for Firebase (using saved sign-in)..."
                               : "Waiting for Firebase. If this never ends, turn on Anonymous sign-in in Firebase.");
    }
    if (returning && millis() - t0 > 30000) {
      idPrefs.clear();   // saved identity no longer works: start over as a new device
      ESP.restart();
    }
  }
  if (!returning) idPrefs.putString("uid", String(auth.token.uid.c_str()));
  deviceUid = idPrefs.getString("uid", "");
  idPrefs.putString("idtok", String(Firebase.getToken()));
  idPrefs.putString("reftok", String(Firebase.getRefreshToken()));
}

void connectWiFi() {
  Serial.println("Connecting to Wi-Fi: " + String(WIFI_SSID));
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  unsigned long t0 = millis();
  while (WiFi.status() != WL_CONNECTED) {
    delay(400);
    Serial.print(".");
    if (millis() - t0 > 20000) {
      Serial.println("\n[FAIL] Wi-Fi not connected. Check the name and password. Retrying...");
      WiFi.disconnect();
      WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
      t0 = millis();
    }
  }
  gWifi = true;
  Serial.println("\n[OK] Wi-Fi connected");
  Serial.println("     IP address: " + WiFi.localIP().toString());
  Serial.println("     Signal: " + String(WiFi.RSSI()) + " dBm");
}

void watchConnection() {
  static bool wifiUp = true, fbUp = true;
  bool w = (WiFi.status() == WL_CONNECTED);
  gWifi = w;
  if (w != wifiUp) {
    wifiUp = w;
    if (w) Serial.println("[OK] Wi-Fi reconnected. IP: " + WiFi.localIP().toString());
    else   Serial.println("[WARN] Wi-Fi connection lost. Reconnecting...");
  }
  bool f = Firebase.ready();
  if (f != fbUp) {
    fbUp = f;
    if (f) Serial.println("[OK] Firebase connection restored");
    else   Serial.println("[WARN] Firebase not ready (waiting for token or network)");
  }
}

// Reads system time (set by NTP) and queues it for the RTC. Uses a fixed UTC+8
// offset so it does not depend on any timezone setting.
bool syncNtp() {
  time_t t = time(nullptr);
  if (t < 1700000000) return false;   // clock not set yet
  t += GMT_OFFSET_SEC;
  struct tm tm;
  gmtime_r(&t, &tm);
  portENTER_CRITICAL(&mux);
  gNtp = {true, (uint16_t)(tm.tm_year + 1900), (uint8_t)(tm.tm_mon + 1), (uint8_t)tm.tm_mday,
          (uint8_t)tm.tm_hour, (uint8_t)tm.tm_min, (uint8_t)tm.tm_sec};
  portEXIT_CRITICAL(&mux);
  return true;
}

void networkLoop() {
  watchConnection();

  // Keep the RTC in step with internet time (retry until set, then hourly)
  static bool ntpDone = false;
  static unsigned long tNtpTry = 0, tNtpOk = 0;
  if ((!ntpDone || millis() - tNtpOk > 3600000UL) && millis() - tNtpTry > 10000) {
    tNtpTry = millis();
    if (syncNtp()) { ntpDone = true; tNtpOk = millis(); }
  }

  if (!Firebase.ready()) return;
  unsigned long now = millis();

  if (!gPaired) {
    gFeedLogPending = false;   // do not log feeds for an unpaired device
    if (now - tOwnerCheck > 3000) {
      tOwnerCheck = now;
      if (ownerState() == 1) { gPaired = true; closePairing(); }
    }
    if (!gPaired && !codePublished && now - tCodeTry > 10000) openPairing();
    if (!gPaired && now - tPrint > 5000) { tPrint = now; printPairingCode(); }
    return;
  }

  if (now - tPublish > PUBLISH_INTERVAL_MS) { tPublish = now; publishReadings(); }
  if (now - tSchedules > SCHEDULE_INTERVAL_MS) { tSchedules = now; readSchedules(); }

  if (gFeedLogPending) {
    char msg[40];
    portENTER_CRITICAL(&mux);
    strncpy(msg, gFeedMsg, sizeof(msg));
    msg[sizeof(msg) - 1] = 0;
    gFeedLogPending = false;
    portEXIT_CRITICAL(&mux);
    logFeed(msg);
  }

  if (now - tOwnerCheck > 30000) {   // notice if the owner unlinked the device
    tOwnerCheck = now;
    if (ownerState() == 0) { gPaired = false; openPairing(); }
  }
}

void networkTask(void*) {
  idPrefs.begin("aquasense", false);
  deviceId = idPrefs.getString("id", "");
  if (deviceId == "") { deviceId = makeId(); idPrefs.putString("id", deviceId); }
  pairCode = PAIRING_CODE;
  base = "devices/" + deviceId + "/";
  Serial.println("Device ID: " + deviceId);

  connectWiFi();
  configTime(0, 0, "pool.ntp.org", "time.google.com");

  config.api_key = API_KEY;
  config.database_url = DATABASE_URL;
  config.token_status_callback = tokenStatusCallback;
  Firebase.reconnectWiFi(true);
  Serial.println("Signing in to Firebase...");
  signIn();
  Serial.println("[OK] Firebase signed in. UID: " + deviceUid);

  // Claim this device node (allowed once, or again by the same UID).
  if (Firebase.RTDB.setString(&fbdo, base + "deviceUid", deviceUid.c_str()))
    Serial.println("[OK] Firebase database connected. Device registered.");
  else
    Serial.println("[FAIL] Firebase database error: " + fbdo.errorReason());

  gPaired = (ownerState() == 1);
  if (!gPaired) openPairing();

  for (;;) {
    networkLoop();
    vTaskDelay(50 / portTICK_PERIOD_MS);
  }
}

// ============================================================
//  SETUP / LOOP
// ============================================================
void setup() {
  Serial.begin(115200);
  delay(300);

  // Outputs first so nothing fires on boot
  pinMode(PUMP_PIN, OUTPUT);
  pumpWrite(false);

  Wire.begin(SDA_PIN, SCL_PIN);
  Wire.beginTransmission(0x27);
  gLcdOk = (Wire.endTransmission() == 0);
  lcd.init();
  lcd.backlight();
  lcd.clear();
  lcdLine(0, "AquaSense");
  lcdLine(1, "Starting...");

  loadRanges();
  loadScheduleFromFlash();

  analogReadResolution(12);
  analogSetPinAttenuation(PH_PIN, ADC_11db);
  analogSetPinAttenuation(TURB_PIN, ADC_11db);
  analogSetPinAttenuation(LEVEL_PIN, ADC_11db);

  EEPROM.begin(32);
  ph.begin();

  tempSensor.begin();
  tempSensor.setWaitForConversion(false);
  tempAddrFound = tempSensor.getAddress(tempAddr, 0);
  if (!tempAddrFound) Serial.println("DS18B20 not detected. Check DATA and 4.7k pull-up.");

  if (!rtc.begin()) {
    Serial.println("DS3231 not detected. Check SDA, SCL, VCC, GND.");
    lcdLine(0, "RTC NOT FOUND");
    lcdLine(1, "Check wiring");
    while (true) delay(100);
  }
  gRtcOk = true;
  if (rtc.lostPower()) {
    Serial.println("RTC lost power. Using compile time until NTP sync.");
    rtc.adjust(DateTime(F(__DATE__), F(__TIME__)));
  }
  nowDt = rtc.now();

  // Servo: park at closed position, then release
  feederServo.attach(SERVO_PIN, 500, 2400);
  feederServo.write(SERVO_CLOSED_ANGLE);
  delay(600);
  feederServo.detach();

  lastKeyMs = millis();
  xTaskCreatePinnedToCore(networkTask, "net", 20480, nullptr, 1, nullptr, 0);
}

void loop() {
  sampleSensors();
  updateTemperature();

  char k = keypad.getKey();
  if (k) handleKey(k);

  updateClockAndSchedule();
  updatePump();
  updateFeeder();
  updateLcd();

  ph.calibration(phVoltage, phTempComp);   // serial calibration: enterph / calph / exitph
}
