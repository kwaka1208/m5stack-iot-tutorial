// ---------------------------------------------------------------
// iot.cpp: この本で書いていくファイル
//
// 関数の中身が「ここを書く」になっているところを、章を進めるごとに
// 1つずつ書いていきます。まだ書いていない関数は、M5Stackの画面の
// お知らせ欄に「○○ をまだ書いていません」と表示されます。
//
// つまずいたときは、answers/ にある各章の完成コードを
// このファイルにコピーすれば、その章の終わりから続けられます。
// ---------------------------------------------------------------
#include <M5Unified.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>
#include <M5UnitENV.h>

#include "iot.h"
#include "settings.h"
#include "root_ca.h"

//@ block parts
// ---------------------------------------------------------------
// 使う部品
// ---------------------------------------------------------------
// ENV IV Unit: 温度・湿度センサー SHT40 と、気圧センサー BMP280
static SHT4X sht4;
static BMP280 bmp;
// ENV III Unit: 温度・湿度センサー SHT30 と、気圧センサー QMP6988
static SHT3X sht3;
static QMP6988 qmp;
//@ at start
static WiFiClient net;           // インターネットとやりとりする通信路
//@ at security
static WiFiClientSecure net;     // 暗号化した通信路（TLS）
//@ end
static PubSubClient mqtt(net);   // MQTTでやりとりする道具
//@ block sensorType
//@ at start
//@ at sensor

// つながっているのが ENV III と ENV IV のどちらか（beginSensor で決める）
enum class SensorType { None, EnvIII, EnvIV };
static SensorType sensorType = SensorType::None;
//@ end

// ===============================================================
// 第6章 画面とボタン
// ===============================================================

//@ block drawReading
// 部屋の測定値を画面に描く。
// x, y は描きはじめる位置（左上）。
// reading.ok が false のとき（まだ測れていないとき）は、値の代わりに "--" を出す。
//@ at start
void drawReading(const Reading& reading, int x, int y) {
  // ここを書く
  NOT_WRITTEN("画面とボタン");
}
//@ at display-buttons
static void drawRow(int x, int y, const char* label, float value, const char* unit) {
  auto& d = M5.Display;
  d.setTextDatum(top_left);
  d.setTextColor(TFT_LIGHTGREY, TFT_BLACK);
  d.setFont(&fonts::lgfxJapanGothic_16);
  d.drawString(label, x, y + 12);

  char text[16];
  if (isnan(value)) {
    snprintf(text, sizeof(text), "--");
  } else {
    snprintf(text, sizeof(text), "%.1f", value);
  }
  d.setTextColor(TFT_WHITE, TFT_BLACK);
  d.setFont(&fonts::FreeSansBold18pt7b);
  d.setTextDatum(top_right);
  d.drawString(text, x + 200, y);

  d.setTextColor(TFT_LIGHTGREY, TFT_BLACK);
  d.setFont(&fonts::lgfxJapanGothic_16);
  d.setTextDatum(top_left);
  d.drawString(unit, x + 210, y + 12);
}

void drawReading(const Reading& reading, int x, int y) {
  drawRow(x, y, "温度", reading.temperature, "℃");
  drawRow(x, y + 42, "湿度", reading.humidity, "%");
  drawRow(x, y + 84, "気圧", reading.pressure, "hPa");
}
//@ end

//@ block checkButtons
// どのボタンが押されたかを調べて、することを返す。
//   ボタンA: 画面を切り替える（ButtonAction::NextPage）
//   ボタンB: 音を鳴らす（ButtonAction::Beep）
//   ボタンC: 今すぐ送る（ButtonAction::SendNow）
//   押されていない: ButtonAction::None
//@ at start
ButtonAction checkButtons() {
  // ここを書く
  NOT_WRITTEN("画面とボタン");
  return ButtonAction::None;
}
//@ at display-buttons
ButtonAction checkButtons() {
  if (M5.BtnA.wasPressed()) return ButtonAction::NextPage;
  if (M5.BtnB.wasPressed()) return ButtonAction::Beep;
  if (M5.BtnC.wasPressed()) return ButtonAction::SendNow;
  return ButtonAction::None;
}
//@ end

//@ block beep
// 短い音を鳴らす。
//@ at start
void beep() {
  // ここを書く
  NOT_WRITTEN("画面とボタン");
}
//@ at display-buttons
void beep() {
  M5.Speaker.tone(2000, 100);  // 2000Hz の音を 100ミリ秒
}
//@ end

// ===============================================================
// 第7章 センサーを読む
// ===============================================================

//@ block beginSensor
// センサーを使えるようにする。ENV III Unit と ENV IV Unit のどちらでもよい。
// 見つかったら true、見つからなかったら false を返す。
// false を返すと、main.cpp が5秒ごとにもう一度呼び出す。
//@ at start
bool beginSensor() {
  // ここを書く
  NOT_WRITTEN("センサーを読む");
  return false;
}
//@ at sensor
bool beginSensor() {
  // Grove端子（ポートA）の線の番号は、機種によって違う。M5Unified が知っている
  int sda = M5.Ex_I2C.getSDA();
  int scl = M5.Ex_I2C.getSCL();

  // 温度・湿度センサーは、どちらも 0x44 にいる。
  // 気圧センサーのアドレスで、ENV IV（0x76）と ENV III（0x70）を見分ける
  if (bmp.begin(&Wire, BMP280_I2C_ADDR, sda, scl, 400000U)) {
    if (!sht4.begin(&Wire, SHT40_I2C_ADDR_44, sda, scl, 400000U)) {
      Serial.println("温度・湿度センサー（SHT40）が見つかりません");
      return false;
    }
    sht4.setPrecision(SHT4X_HIGH_PRECISION);
    sht4.setHeater(SHT4X_NO_HEATER);
    bmp.setSampling(BMP280::MODE_NORMAL, BMP280::SAMPLING_X2, BMP280::SAMPLING_X16,
                    BMP280::FILTER_X16, BMP280::STANDBY_MS_500);
    sensorType = SensorType::EnvIV;
    Serial.println("ENV IV Unit が見つかりました");
    return true;
  }

  if (qmp.begin(&Wire, QMP6988_SLAVE_ADDRESS_L, sda, scl, 400000U)) {
    if (!sht3.begin(&Wire, SHT3X_I2C_ADDR, sda, scl, 400000U)) {
      Serial.println("温度・湿度センサー（SHT30）が見つかりません");
      return false;
    }
    sensorType = SensorType::EnvIII;
    Serial.println("ENV III Unit が見つかりました");
    return true;
  }

  Serial.println("センサー（ENV III / ENV IV）が見つかりません");
  return false;
}
//@ end

//@ block readSensor
// センサーから温度・湿度・気圧を読み取り、out に入れる。
// 読み取れたら true、失敗したら false を返す。
//@ at start
bool readSensor(Reading& out) {
  // ここを書く
  NOT_WRITTEN("センサーを読む");
  return false;
}
//@ at sensor
bool readSensor(Reading& out) {
  if (sensorType == SensorType::EnvIV) {
    if (!sht4.update() || !bmp.update()) return false;
    out.temperature = sht4.cTemp;
    out.humidity = sht4.humidity;
    out.pressure = bmp.pressure / 100.0f;  // Pa を hPa にする
  } else if (sensorType == SensorType::EnvIII) {
    if (!sht3.update() || !qmp.update()) return false;
    out.temperature = sht3.cTemp;
    out.humidity = sht3.humidity;
    out.pressure = qmp.pressure / 100.0f;  // Pa を hPa にする
  } else {
    return false;
  }
  out.ok = true;
  return true;
}
//@ end

//@ block isTimeTo
// 前回（last）から interval ミリ秒たっていたら、last を今の時刻にして true を返す。
// まだなら false を返す。
// 書くまでは、いつでも true を返す（そのため、毎回計測してしまう）。
//@ at start
bool isTimeTo(uint32_t& last, uint32_t interval) {
  // ここを書く
  NOT_WRITTEN("止まらないプログラム");
  return true;
}
//@ at non-blocking
bool isTimeTo(uint32_t& last, uint32_t interval) {
  uint32_t now = millis();
  if (now - last < interval) return false;
  last = now;
  return true;
}
//@ end

// ===============================================================
// 第9章 Wi-Fiにつなぐ
// ===============================================================

//@ block beginWiFi
// Wi-Fi への接続を始める。つながるのを待たずに、すぐ戻る。
//@ at start
void beginWiFi() {
  // ここを書く
  NOT_WRITTEN("Wi-Fiにつなぐ");
}
//@ at wifi
void beginWiFi() {
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  Serial.printf("Wi-Fi「%s」につないでいます\n", WIFI_SSID);
}
//@ end

//@ block keepWiFi
// Wi-Fi につながっていれば true を返す。
// 切れていたら、10秒ごとにつなぎ直しを試みて false を返す。
//@ at start
bool keepWiFi() {
  // ここを書く
  NOT_WRITTEN("Wi-Fiにつなぐ");
  return false;
}
//@ at wifi
bool keepWiFi() {
  if (WiFi.status() == WL_CONNECTED) return true;

  static uint32_t lastTry = millis();
  if (millis() - lastTry >= 10000) {
    lastTry = millis();
    Serial.println("Wi-Fiにつなぎ直します");
    WiFi.disconnect();
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  }
  return false;
}
//@ end

//@ block beginClock
// インターネットの時計（NTPサーバー）から時刻を受け取り、日本時間に合わせる。
//@ at start
void beginClock() {
  // ここを書く
  NOT_WRITTEN("Wi-Fiにつなぐ");
}
//@ at wifi
void beginClock() {
  configTzTime("JST-9", "ntp.nict.jp", "pool.ntp.org");
}
//@ end

// ===============================================================
// 第10章 Web APIから情報を取る
// ===============================================================

//@ block fetchWeather
// Open-Meteo の Web API から、config.h の緯度・経度の、今の天気を取得して out に入れる。
// 取得できたら true、失敗したら false を返す。
//@ at start
bool fetchWeather(Weather& out) {
  // ここを書く
  NOT_WRITTEN("Web APIから情報を取る");
  return false;
}
//@ at web-api
bool fetchWeather(Weather& out) {
  char url[256];
  snprintf(url, sizeof(url),
           "http://api.open-meteo.com/v1/forecast?latitude=%.4f&longitude=%.4f"
           "&current=temperature_2m,relative_humidity_2m,weather_code",
           LATITUDE, LONGITUDE);

  HTTPClient http;
  http.setTimeout(5000);
  if (!http.begin(url)) return false;
  int status = http.GET();
  if (status != 200) {
    Serial.printf("天気を取得できませんでした（%d）\n", status);
    http.end();
    return false;
  }
  String body = http.getString();
  http.end();

  JsonDocument doc;
  DeserializationError error = deserializeJson(doc, body);
  if (error) {
    Serial.printf("天気のデータを読めませんでした（%s）\n", error.c_str());
    return false;
  }
  JsonObject current = doc["current"];
  if (current.isNull()) return false;

  out.temperature = current["temperature_2m"] | NAN;
  out.humidity = current["relative_humidity_2m"] | NAN;
  out.code = current["weather_code"] | -1;
  out.ok = true;
  Serial.printf("外の天気: %.1f℃ %.0f%%（コード %d）\n", out.temperature, out.humidity, out.code);
  return true;
}
//@ end

// ===============================================================
// 第11章 MQTTでデータを送る
// ===============================================================

//@ block topicFor
// この機器のトピックを作る。kind は "env"（測定値）"status"（状態）"cmd"（命令）のどれか。
// 例: m5iot/<グループ名>/<機器ID>/env
//@ at start
String topicFor(const char* kind) {
  // ここを書く
  NOT_WRITTEN("MQTTでデータを送る");
  return String();
}
//@ at mqtt-publish
String topicFor(const char* kind) {
  return String("m5iot/") + GROUP_NAME + "/" + deviceId() + "/" + kind;
}
//@ end

//@ block onMessage
//@ at start
//@ at remote-control
// ブローカーからメッセージが届いたときに呼ばれる。中身を文字列にして handleCommand に渡す
static void onMessage(char* topic, byte* payload, unsigned int length) {
  String text;
  text.reserve(length);
  for (unsigned int i = 0; i < length; i++) text += (char)payload[i];
  Serial.printf("命令が届きました: %s\n", text.c_str());
  handleCommand(text.c_str());
}

//@ end
//@ block beginMqtt
// MQTTブローカーの場所を設定する。
//@ at start
void beginMqtt() {
  // ここを書く
  NOT_WRITTEN("MQTTでデータを送る");
}
//@ at mqtt-publish
void beginMqtt() {
  mqtt.setServer(MQTT_HOST, MQTT_PORT);
  mqtt.setBufferSize(512);
}
//@ at remote-control
void beginMqtt() {
  mqtt.setServer(MQTT_HOST, MQTT_PORT);
  mqtt.setBufferSize(512);
  mqtt.setCallback(onMessage);  // メッセージが届いたら onMessage を呼ぶ
}
//@ at security
void beginMqtt() {
  net.setCACert(ROOT_CA);  // 相手が本物のブローカーかを、証明書で確かめる
  mqtt.setServer(MQTT_HOST, MQTT_PORT);
  mqtt.setBufferSize(512);
  mqtt.setCallback(onMessage);
}
//@ end

//@ block keepMqtt
// ブローカーにつながっていれば、届いたメッセージを処理して true を返す。
// 切れていたら、5秒ごとにつなぎ直しを試みる。つながったら true、だめなら false を返す。
//@ at start
bool keepMqtt() {
  // ここを書く
  NOT_WRITTEN("MQTTでデータを送る");
  return false;
}
//@ at mqtt-publish
bool keepMqtt() {
  if (mqtt.connected()) {
    mqtt.loop();
    return true;
  }

  static uint32_t lastTry = 0;
  static bool tried = false;
  if (tried && millis() - lastTry < 5000) return false;
  tried = true;
  lastTry = millis();

  String clientId = String("m5iot-") + deviceId();
  // ユーザー名がない（公開ブローカー）ときは nullptr を渡す
  const char* user = strlen(MQTT_USER) > 0 ? MQTT_USER : nullptr;
  const char* password = strlen(MQTT_PASSWORD) > 0 ? MQTT_PASSWORD : nullptr;

  if (!mqtt.connect(clientId.c_str(), user, password)) {
    Serial.printf("MQTTブローカーにつながりませんでした（%d）\n", mqtt.state());
    return false;
  }
  return true;
}
//@ at remote-control
bool keepMqtt() {
  if (mqtt.connected()) {
    mqtt.loop();
    return true;
  }

  static uint32_t lastTry = 0;
  static bool tried = false;
  if (tried && millis() - lastTry < 5000) return false;
  tried = true;
  lastTry = millis();

  String clientId = String("m5iot-") + deviceId();
  const char* user = strlen(MQTT_USER) > 0 ? MQTT_USER : nullptr;
  const char* password = strlen(MQTT_PASSWORD) > 0 ? MQTT_PASSWORD : nullptr;

  // LWT: この機器が突然切れたら、ブローカーが代わりに「offline」を送ってくれる
  String statusTopic = topicFor("status");
  JsonDocument will;
  will["state"] = "offline";
  will["name"] = DEVICE_NAME;
  char willText[128];
  serializeJson(will, willText);

  if (!mqtt.connect(clientId.c_str(), user, password, statusTopic.c_str(), 1, true, willText)) {
    Serial.printf("MQTTブローカーにつながりませんでした（%d）\n", mqtt.state());
    return false;
  }

  // つながったことを知らせる（retain で残しておく）
  JsonDocument status;
  status["state"] = "online";
  status["name"] = DEVICE_NAME;
  char statusText[128];
  size_t length = serializeJson(status, statusText);
  mqtt.publish(statusTopic.c_str(), (const uint8_t*)statusText, length, true);

  // 自分あての命令を受け取る
  mqtt.subscribe(topicFor("cmd").c_str());
  return true;
}
//@ end

//@ block publishReading
// 測定値と知らせの種類を JSON にまとめて、topicFor("env") に送る。
// 最後の値がブローカーに残るよう、retain を付ける。送れたら true を返す。
//@ at start
bool publishReading(const Reading& reading, Alert alert) {
  // ここを書く
  NOT_WRITTEN("MQTTでデータを送る");
  return false;
}
//@ at mqtt-publish
bool publishReading(const Reading& reading, Alert alert) {
  JsonDocument doc;
  doc["temperature"] = serialized(String(reading.temperature, 1));
  doc["humidity"] = serialized(String(reading.humidity, 1));
  doc["pressure"] = serialized(String(reading.pressure, 1));
  doc["alert"] = alertName(alert);
  time_t now = time(nullptr);
  if (now > 1700000000) doc["time"] = (long)now;  // 時刻がわかっていれば付ける

  char text[256];
  size_t length = serializeJson(doc, text);
  return mqtt.publish(topicFor("env").c_str(), (const uint8_t*)text, length, true);
}
//@ end

// ===============================================================
// 第13章 ブラウザから操作する
// ===============================================================

//@ block handleCommand
// ブラウザから届いた命令（JSON）に従って動く。
//   {"action": "beep"}                     … 音を鳴らす
//   {"action": "message", "text": "..."}   … 画面にメッセージを出す（20文字くらいまで表示できる）
// 知らない命令は、何もしない。
//@ at start
void handleCommand(const char* payload) {
  // ここを書く
  NOT_WRITTEN("ブラウザから操作する");
}
//@ at remote-control
void handleCommand(const char* payload) {
  JsonDocument doc;
  if (deserializeJson(doc, payload)) {
    Serial.println("命令を読めませんでした");
    return;
  }
  const char* action = doc["action"] | "";
  if (strcmp(action, "beep") == 0) {
    beep();
  } else if (strcmp(action, "message") == 0) {
    showMessage(doc["text"] | "");
  } else {
    Serial.printf("知らない命令です: %s\n", action);
  }
}
//@ end

// ===============================================================
// 第14章 しきい値で知らせる
// ===============================================================

//@ block judgeAlert
// 測定値から、知らせの種類を決めて返す。current は今の知らせ。
// 知らせを出したあとは、しきい値から MARGIN だけ戻るまで解除しない（ヒステリシス）。
// 書くまでは、いつも Alert::None（知らせなし）を返す。
//@ at start
Alert judgeAlert(const Reading& reading, Alert current) {
  // ここを書く
  NOT_WRITTEN("しきい値で知らせる");
  return Alert::None;
}
//@ at alert
Alert judgeAlert(const Reading& reading, Alert current) {
  if (!reading.ok) return current;

  // 今の知らせを、まだ続けるか
  switch (current) {
    case Alert::Hot:
      if (reading.temperature > TEMPERATURE_HIGH - TEMPERATURE_MARGIN) return Alert::Hot;
      break;
    case Alert::Cold:
      if (reading.temperature < TEMPERATURE_LOW + TEMPERATURE_MARGIN) return Alert::Cold;
      break;
    case Alert::Humid:
      if (reading.humidity > HUMIDITY_HIGH - HUMIDITY_MARGIN) return Alert::Humid;
      break;
    case Alert::Dry:
      if (reading.humidity < HUMIDITY_LOW + HUMIDITY_MARGIN) return Alert::Dry;
      break;
    default:
      break;
  }

  // 新しく知らせるか（温度を先に見る）
  if (reading.temperature >= TEMPERATURE_HIGH) return Alert::Hot;
  if (reading.temperature <= TEMPERATURE_LOW) return Alert::Cold;
  if (reading.humidity >= HUMIDITY_HIGH) return Alert::Humid;
  if (reading.humidity <= HUMIDITY_LOW) return Alert::Dry;
  return Alert::None;
}
//@ end

// ===============================================================
// 第15章 電池で動かす
// ===============================================================

//@ block sleepUntilNext
// seconds 秒のあいだ、ディープスリープで眠る。
// 目が覚めると、setup() から始まる。
//@ at start
void sleepUntilNext(uint32_t seconds) {
  // ここを書く
  NOT_WRITTEN("電池で動かす");
}
//@ at battery
void sleepUntilNext(uint32_t seconds) {
  Serial.printf("%lu秒眠ります\n", (unsigned long)seconds);

  // 「眠っている」ことを知らせてから、きちんと切断する
  if (mqtt.connected()) {
    JsonDocument status;
    status["state"] = "sleeping";
    status["name"] = DEVICE_NAME;
    char text[128];
    size_t length = serializeJson(status, text);
    mqtt.publish(topicFor("status").c_str(), (const uint8_t*)text, length, true);
    mqtt.disconnect();
  }
  WiFi.disconnect(true);
  Serial.flush();

  M5.Display.sleep();
  M5.Power.deepSleep((uint64_t)seconds * 1000000ULL, false);
}
//@ end
