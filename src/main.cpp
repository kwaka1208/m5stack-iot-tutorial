// ---------------------------------------------------------------
// main.cpp: 画面の枠組みと、全体の流れ
//
// この本では書き換えません。
// iot.cpp に書いた関数が、どこでどう使われているかを知りたいときに
// 読んでください。「iot.cpp の○○」というコメントが目印です。
// ---------------------------------------------------------------
#include <M5Unified.h>
#include <WiFi.h>
#include <Wire.h>
#include <time.h>

#include "iot.h"
#include "settings.h"

// ---- 画面の配置（320 x 240） ----
static constexpr int SCREEN_W = 320;
static constexpr int HEADER_H = 24;    // いちばん上: 名前・接続状態・時刻
static constexpr int MAIN_Y = 26;      // まんなか: 測定値・情報
static constexpr int MAIN_H = 154;
static constexpr int NOTICE_Y = 182;   // お知らせ欄
static constexpr int NOTICE_H = 26;
static constexpr int FOOTER_Y = 210;   // いちばん下: ボタンの説明
static constexpr int FOOTER_H = 30;
static constexpr int PAGE_COUNT = 2;   // 0: 部屋の様子 1: 機器の情報

static const lgfx::IFont* JP_FONT = &fonts::lgfxJapanGothic_16;

// ---- 状態 ----
static Reading reading;
static Weather weather;
static Alert alert = Alert::None;
static int page = 0;
static bool sensorReady = false;
static bool wifiReady = false;
static bool mqttStarted = false;
static bool mqttReady = false;
static bool clockStarted = false;
static bool sendNow = false;
static bool publishedOnce = false;
static uint32_t lastPublishedAt = 0;
static bool mainDirty = true;
static bool noticeDirty = true;

static char messageText[128] = "";
static uint32_t messageUntil = 0;

// まだ書いていない関数のうち、いちばん前の節のもの
static int notWrittenOrder = 999;
static char notWrittenText[96] = "";
static char notWrittenLog[192] = "";

// ---------------------------------------------------------------
// iot.cpp から使える関数（iot.h を参照）
// ---------------------------------------------------------------

const char* deviceId() {
  static char id[7] = "";
  if (id[0] == '\0') {
    uint64_t mac = ESP.getEfuseMac();
    snprintf(id, sizeof(id), "%02x%02x%02x", (uint8_t)(mac >> 24), (uint8_t)(mac >> 32),
             (uint8_t)(mac >> 40));
  }
  return id;
}

const char* alertName(Alert value) {
  switch (value) {
    case Alert::Dry: return "dry";
    case Alert::Humid: return "humid";
    case Alert::Cold: return "cold";
    case Alert::Hot: return "hot";
    default: return "none";
  }
}

void showMessage(const char* text) {
  snprintf(messageText, sizeof(messageText), "%s", text);
  messageUntil = millis() + 10000;
  noticeDirty = true;
  Serial.printf("[メッセージ] %s\n", text);
}

struct ChapterOrder {
  const char* title;
  int order;
  const char* label;  // 本の節番号
};
static const ChapterOrder CHAPTERS[] = {
    {"画面とボタン", 6, "2-1"},          {"センサーを読む", 7, "2-2"},
    {"止まらないプログラム", 8, "2-3"},  {"Wi-Fiにつなぐ", 9, "3-1"},
    {"Web APIから情報を取る", 10, "3-2"}, {"MQTTでデータを送る", 11, "3-3"},
    {"ブラウザから操作する", 13, "4-2"}, {"しきい値で知らせる", 14, "5-1"},
    {"電池で動かす", 15, "5-2"},
};

void notWritten(const char* function, const char* chapter) {
  int order = 998;
  const char* label = "";
  for (const auto& c : CHAPTERS) {
    if (strcmp(c.title, chapter) == 0) {
      order = c.order;
      label = c.label;
    }
  }
  if (order >= notWrittenOrder) return;
  notWrittenOrder = order;
  // 画面は横幅が狭いので、関数の名前だけを出す。節の名前はシリアルモニターに出す
  snprintf(notWrittenText, sizeof(notWrittenText), "%s をまだ書いていません", function);
  snprintf(notWrittenLog, sizeof(notWrittenLog), "[まだ書いていません] iot.cpp の %s（%s %s）",
           function, label, chapter);
  Serial.println(notWrittenLog);
  noticeDirty = true;
}

// ---------------------------------------------------------------
// 表示
// ---------------------------------------------------------------

static bool sameReading(const Reading& a, const Reading& b) {
  if (a.ok != b.ok) return false;
  if (!a.ok) return true;
  return a.temperature == b.temperature && a.humidity == b.humidity && a.pressure == b.pressure;
}

static bool hasBattery() {
  // Basic は、電池の残量を調べる部品と Grove端子が同じ線を使うため、残量は表示しない
  auto board = M5.getBoard();
  return board == m5::board_t::board_M5StackCore2 || board == m5::board_t::board_M5StackCoreS3 ||
         board == m5::board_t::board_M5StackCoreS3SE;
}

static const char* weatherName(int code) {
  if (code == 0 || code == 1) return "晴れ";
  if (code == 2) return "晴れ時々くもり";
  if (code == 3) return "くもり";
  if (code == 45 || code == 48) return "霧";
  if (code >= 51 && code <= 57) return "霧雨";
  if (code >= 61 && code <= 67) return "雨";
  if (code >= 71 && code <= 77) return "雪";
  if (code >= 80 && code <= 82) return "にわか雨";
  if (code == 85 || code == 86) return "にわか雪";
  if (code >= 95) return "雷雨";
  return "";
}

static const char* alertText(Alert value) {
  switch (value) {
    case Alert::Dry: return "乾燥しています。加湿しましょう";
    case Alert::Humid: return "湿度が高めです。換気しましょう";
    case Alert::Cold: return "寒くなっています。暖かくしましょう";
    case Alert::Hot: return "暑くなっています。熱中症に注意";
    default: return "";
  }
}

static void drawHeader() {
  auto& d = M5.Display;
  d.fillRect(0, 0, SCREEN_W, HEADER_H, TFT_NAVY);
  d.setFont(JP_FONT);
  d.setTextSize(1);
  d.setTextDatum(middle_left);
  d.setTextColor(TFT_WHITE, TFT_NAVY);
  d.drawString(DEVICE_NAME, 6, HEADER_H / 2);

  // 右から順に: 時刻・電池・MQTT・Wi-Fi
  int x = SCREEN_W - 6;
  d.setTextDatum(middle_right);
  char text[16];
  time_t now = time(nullptr);
  if (now > 1700000000) {
    struct tm t;
    localtime_r(&now, &t);
    strftime(text, sizeof(text), "%H:%M", &t);
  } else {
    strcpy(text, "--:--");
  }
  d.setTextColor(TFT_WHITE, TFT_NAVY);
  d.drawString(text, x, HEADER_H / 2);
  x -= d.textWidth(text) + 8;

  if (hasBattery()) {
    snprintf(text, sizeof(text), "%d%%", (int)M5.Power.getBatteryLevel());
    d.drawString(text, x, HEADER_H / 2);
    x -= d.textWidth(text) + 8;
  }

  d.setTextColor(mqttReady ? TFT_GREENYELLOW : TFT_DARKGREY, TFT_NAVY);
  d.drawString("MQTT", x, HEADER_H / 2);
  x -= d.textWidth("MQTT") + 8;
  d.setTextColor(wifiReady ? TFT_GREENYELLOW : TFT_DARKGREY, TFT_NAVY);
  d.drawString("Wi-Fi", x, HEADER_H / 2);
}

static void drawRoomPage() {
  auto& d = M5.Display;
  // iot.cpp の drawReading: 部屋の測定値を描く
  d.setFont(JP_FONT);
  d.setTextSize(1);
  d.setTextDatum(top_left);
  d.setTextColor(TFT_WHITE, TFT_BLACK);
  drawReading(reading, 12, MAIN_Y + 4);

  // 外の天気（iot.cpp の fetchWeather で取得したもの）
  d.setFont(JP_FONT);
  d.setTextSize(1);
  d.setTextDatum(bottom_left);
  d.setTextColor(TFT_LIGHTGREY, TFT_BLACK);
  char text[80];
  if (weather.ok) {
    snprintf(text, sizeof(text), "外  %.1f℃  %.0f%%  %s", weather.temperature, weather.humidity,
             weatherName(weather.code));
  } else {
    snprintf(text, sizeof(text), "外  --");
  }
  d.drawString(text, 12, MAIN_Y + MAIN_H - 2);
}

static void drawInfoPage() {
  auto& d = M5.Display;
  d.setFont(JP_FONT);
  d.setTextSize(1);
  d.setTextDatum(top_left);
  d.setTextColor(TFT_WHITE, TFT_BLACK);
  int y = MAIN_Y + 6;
  const int step = 21;
  char text[96];

  snprintf(text, sizeof(text), "機器ID    %s", deviceId());
  d.drawString(text, 12, y);
  y += step;
  snprintf(text, sizeof(text), "グループ  %s", GROUP_NAME);
  d.drawString(text, 12, y);
  y += step;
  if (wifiReady) {
    snprintf(text, sizeof(text), "Wi-Fi     %s", WiFi.localIP().toString().c_str());
  } else {
    snprintf(text, sizeof(text), "Wi-Fi     %s（未接続）", WIFI_SSID);
  }
  d.drawString(text, 12, y);
  y += step;
  snprintf(text, sizeof(text), "MQTT      %s:%d", MQTT_HOST, MQTT_PORT);
  d.drawString(text, 12, y);
  y += step;
  if (publishedOnce) {
    snprintf(text, sizeof(text), "送信      %lu秒前", (unsigned long)((millis() - lastPublishedAt) / 1000));
  } else {
    snprintf(text, sizeof(text), "送信      まだ送っていません");
  }
  d.drawString(text, 12, y);
  y += step;

  if (!SECRETS_READY) {
    d.setTextColor(TFT_ORANGE, TFT_BLACK);
    d.drawString("secrets.h がありません", 12, y);
  } else if (strcmp(GROUP_NAME, "change-me") == 0) {
    d.setTextColor(TFT_ORANGE, TFT_BLACK);
    d.drawString("config.h のグループ名を決めましょう", 12, y);
  }
}

static void drawMain() {
  M5.Display.startWrite();
  M5.Display.fillRect(0, MAIN_Y, SCREEN_W, MAIN_H, TFT_BLACK);
  if (page == 0) {
    drawRoomPage();
  } else {
    drawInfoPage();
  }
  M5.Display.endWrite();
}

static void drawNotice() {
  auto& d = M5.Display;
  const char* text = "";
  uint16_t bg = TFT_BLACK;
  uint16_t fg = TFT_WHITE;
  if (messageUntil != 0 && (int32_t)(millis() - messageUntil) < 0) {
    text = messageText;
    bg = TFT_BLUE;
  } else if (alert != Alert::None) {
    text = alertText(alert);
    bg = (alert == Alert::Hot || alert == Alert::Cold) ? TFT_RED : TFT_ORANGE;
  } else if (notWrittenText[0] != '\0') {
    text = notWrittenText;
    bg = TFT_YELLOW;
    fg = TFT_BLACK;
  } else if (!SECRETS_READY) {
    text = "secrets.h がありません";
    bg = TFT_ORANGE;
    fg = TFT_BLACK;
  }
  d.fillRect(0, NOTICE_Y, SCREEN_W, NOTICE_H, bg);
  if (text[0] == '\0') return;
  d.setFont(JP_FONT);
  d.setTextSize(1);
  d.setTextColor(fg, bg);
  d.setTextDatum(middle_left);
  // 長い文は、入るところまで表示する
  d.setClipRect(0, NOTICE_Y, SCREEN_W, NOTICE_H);
  d.drawString(text, 6, NOTICE_Y + NOTICE_H / 2);
  d.clearClipRect();
}

static void drawFooter() {
  auto& d = M5.Display;
  d.fillRect(0, FOOTER_Y, SCREEN_W, FOOTER_H, TFT_BLACK);
  d.setFont(JP_FONT);
  d.setTextSize(1);
  d.setTextDatum(middle_center);
  const char* labels[] = {"画面", "音", "送信"};
  for (int i = 0; i < 3; i++) {
    int cx = 53 + i * 107;
    d.drawRoundRect(cx - 44, FOOTER_Y + 3, 88, FOOTER_H - 6, 6, TFT_DARKGREY);
    d.setTextColor(TFT_WHITE, TFT_BLACK);
    d.drawString(labels[i], cx, FOOTER_Y + FOOTER_H / 2);
  }
}

// ---------------------------------------------------------------
// 起動したときに1回だけ動く
// ---------------------------------------------------------------

static void scanI2C() {
  // Grove端子（ポートA）につながっている部品のアドレスを、シリアルモニターに出す
  int sda = M5.Ex_I2C.getSDA();
  int scl = M5.Ex_I2C.getSCL();
  Wire.begin(sda, scl);
  Serial.printf("I2Cスキャン（SDA=%d, SCL=%d）:", sda, scl);
  int found = 0;
  for (uint8_t address = 1; address < 127; address++) {
    Wire.beginTransmission(address);
    if (Wire.endTransmission() == 0) {
      Serial.printf(" 0x%02X", address);
      found++;
    }
  }
  Serial.println(found ? "" : " 見つかりませんでした");
}

void setup() {
  auto cfg = M5.config();
  M5.begin(cfg);
  Serial.begin(115200);
  // シリアルモニターがつながるのを、少しだけ待つ（起動直後の表示を見逃さないように）
  uint32_t waitStart = millis();
  while (!Serial && millis() - waitStart < 1500) delay(10);

  // CoreS3 には押しボタンがないので、画面の下の部分をボタンA・B・Cとして使う
  auto board = M5.getBoard();
  if (board == m5::board_t::board_M5StackCoreS3 || board == m5::board_t::board_M5StackCoreS3SE) {
    M5.setTouchButtonHeight(FOOTER_H);
  }

  M5.Display.setRotation(1);
  M5.Display.setBrightness(USE_DEEP_SLEEP ? 40 : 120);
  M5.Display.fillScreen(TFT_BLACK);
  M5.Speaker.setVolume(96);

  Serial.println();
  Serial.printf("環境モニター 起動しました（機器ID: %s）\n", deviceId());
  scanI2C();

  drawHeader();
  drawFooter();

  // iot.cpp の beginWiFi: Wi-Fi への接続を始める
  beginWiFi();
}

// ---------------------------------------------------------------
// setup() のあと、ずっと繰り返し動く
// ---------------------------------------------------------------

void loop() {
  M5.update();

  // iot.cpp の checkButtons: どのボタンが押されたか
  switch (checkButtons()) {
    case ButtonAction::NextPage:
      page = (page + 1) % PAGE_COUNT;
      mainDirty = true;
      break;
    case ButtonAction::Beep:
      beep();  // iot.cpp の beep
      break;
    case ButtonAction::SendNow:
      if (mqttReady) {
        sendNow = true;
      } else {
        showMessage("MQTTにつながっていません");
      }
      break;
    default:
      break;
  }

  // ---- センサー ----
  static uint32_t lastSensorTry = 0;
  static bool sensorTried = false;
  if (!sensorReady && (!sensorTried || millis() - lastSensorTry >= 5000)) {
    sensorTried = true;
    lastSensorTry = millis();
    sensorReady = beginSensor();  // iot.cpp の beginSensor
  }

  // iot.cpp の isTimeTo: 計測する時間になったか
  static uint32_t lastMeasure = (uint32_t)(0 - MEASURE_INTERVAL_MS);
  if (isTimeTo(lastMeasure, MEASURE_INTERVAL_MS)) {
    Reading next;
    if (!(sensorReady && readSensor(next))) {  // iot.cpp の readSensor
      next = Reading();
      sensorReady = false;
    }
    // 値が変わったときだけ、描き直す
    if (!sameReading(next, reading)) mainDirty = true;
    reading = next;
    // iot.cpp の judgeAlert: 知らせるかどうか
    Alert nextAlert = judgeAlert(reading, alert);
    if (nextAlert != alert) {
      if (nextAlert != Alert::None) beep();
      alert = nextAlert;
      noticeDirty = true;
    }
  }

  // ---- Wi-Fi ----
  bool wifiNow = keepWiFi();  // iot.cpp の keepWiFi
  if (wifiNow != wifiReady) {
    wifiReady = wifiNow;
    if (wifiReady) Serial.printf("Wi-Fiにつながりました（%s）\n", WiFi.localIP().toString().c_str());
    mainDirty = true;
  }
  if (wifiReady && !clockStarted) {
    clockStarted = true;
    beginClock();  // iot.cpp の beginClock
  }

  // ---- 外の天気 ----
  static uint32_t lastWeather = (uint32_t)(0 - WEATHER_INTERVAL_MS);
  if (wifiReady && isTimeTo(lastWeather, WEATHER_INTERVAL_MS)) {
    Weather next;
    if (fetchWeather(next)) {  // iot.cpp の fetchWeather
      weather = next;
      mainDirty = true;
    } else {
      // 失敗したら、1分後にもう一度
      lastWeather = millis() - WEATHER_INTERVAL_MS + 60000;
    }
  }

  // ---- MQTT ----
  if (wifiReady && !mqttStarted) {
    mqttStarted = true;
    beginMqtt();  // iot.cpp の beginMqtt
  }
  bool mqttNow = wifiReady && mqttStarted && keepMqtt();  // iot.cpp の keepMqtt
  if (mqttNow != mqttReady) {
    mqttReady = mqttNow;
    if (mqttReady) Serial.println("MQTTブローカーにつながりました");
    mainDirty = true;
  }

  static uint32_t lastPublish = (uint32_t)(0 - PUBLISH_INTERVAL_MS);
  if (mqttReady && reading.ok && (isTimeTo(lastPublish, PUBLISH_INTERVAL_MS) || sendNow)) {
    if (sendNow) showMessage("送信します");
    sendNow = false;
    // iot.cpp の publishReading: 測定値を送る
    if (publishReading(reading, alert)) {
      publishedOnce = true;
      lastPublishedAt = millis();
      Serial.printf("送信しました（%.1f℃ %.1f%% %.1fhPa）\n", reading.temperature, reading.humidity,
                    reading.pressure);
    } else {
      Serial.println("送信に失敗しました");
    }
  }

  // ---- 電池で動かすとき ----
  // 1回送れたら（または、つながらないまま1分たったら）眠る
  if (USE_DEEP_SLEEP && (publishedOnce || millis() > 60000)) {
    sleepUntilNext(SLEEP_SECONDS);  // iot.cpp の sleepUntilNext
  }

  // ---- まだ書いていない関数を、30秒ごとにシリアルモニターにも出す ----
  static uint32_t lastReminder = millis();
  if (notWrittenLog[0] != '\0' && millis() - lastReminder >= 30000) {
    lastReminder = millis();
    Serial.println(notWrittenLog);
  }

  // ---- 画面 ----
  static uint32_t lastHeader = 0;
  if (millis() - lastHeader >= 1000) {
    lastHeader = millis();
    drawHeader();
    if (page == 1) mainDirty = true;  // 「○秒前」を更新する
  }
  static bool messageShown = false;
  bool messageNow = messageUntil != 0 && (int32_t)(millis() - messageUntil) < 0;
  if (messageNow != messageShown) {
    messageShown = messageNow;
    noticeDirty = true;
  }
  if (mainDirty) {
    mainDirty = false;
    drawMain();
  }
  if (noticeDirty) {
    noticeDirty = false;
    drawNotice();
  }
}
