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

// ---------------------------------------------------------------
// 使う部品
// ---------------------------------------------------------------
static SHT4X sht4;    // 温度・湿度センサー（ENV IV Unit の中にある SHT40）
static BMP280 bmp;    // 気圧センサー（ENV IV Unit の中にある BMP280）
static WiFiClient net;           // インターネットとやりとりする通信路
static PubSubClient mqtt(net);   // MQTTでやりとりする道具

// ===============================================================
// 章「画面とボタン」
// ===============================================================

// 部屋の測定値を画面に描く。
// x, y は描きはじめる位置（左上）。
// reading.ok が false のとき（まだ測れていないとき）は、値の代わりに "--" を出す。
void drawReading(const Reading& reading, int x, int y) {
  // ここを書く
  NOT_WRITTEN("画面とボタン");
}

// どのボタンが押されたかを調べて、することを返す。
//   ボタンA: 画面を切り替える（ButtonAction::NextPage）
//   ボタンB: 音を鳴らす（ButtonAction::Beep）
//   ボタンC: 今すぐ送る（ButtonAction::SendNow）
//   押されていない: ButtonAction::None
ButtonAction checkButtons() {
  // ここを書く
  NOT_WRITTEN("画面とボタン");
  return ButtonAction::None;
}

// 短い音を鳴らす。
void beep() {
  // ここを書く
  NOT_WRITTEN("画面とボタン");
}

// ===============================================================
// 章「センサーを読む」
// ===============================================================

// センサーを使えるようにする。
// 見つかったら true、見つからなかったら false を返す。
// false を返すと、main.cpp が5秒ごとにもう一度呼び出す。
bool beginSensor() {
  // ここを書く
  NOT_WRITTEN("センサーを読む");
  return false;
}

// センサーから温度・湿度・気圧を読み取り、out に入れる。
// 読み取れたら true、失敗したら false を返す。
bool readSensor(Reading& out) {
  // ここを書く
  NOT_WRITTEN("センサーを読む");
  return false;
}

// ===============================================================
// 章「止まらないプログラム」
// ===============================================================

// 前回（last）から interval ミリ秒たっていたら、last を今の時刻にして true を返す。
// まだなら false を返す。
// 書くまでは、いつでも true を返す（そのため、毎回計測してしまう）。
bool isTimeTo(uint32_t& last, uint32_t interval) {
  // ここを書く
  NOT_WRITTEN("止まらないプログラム");
  return true;
}

// ===============================================================
// 章「Wi-Fiにつなぐ」
// ===============================================================

// Wi-Fi への接続を始める。つながるのを待たずに、すぐ戻る。
void beginWiFi() {
  // ここを書く
  NOT_WRITTEN("Wi-Fiにつなぐ");
}

// Wi-Fi につながっていれば true を返す。
// 切れていたら、10秒ごとにつなぎ直しを試みて false を返す。
bool keepWiFi() {
  // ここを書く
  NOT_WRITTEN("Wi-Fiにつなぐ");
  return false;
}

// インターネットの時計（NTPサーバー）から時刻を受け取り、日本時間に合わせる。
void beginClock() {
  // ここを書く
  NOT_WRITTEN("Wi-Fiにつなぐ");
}

// ===============================================================
// 章「Web APIから情報を取る」
// ===============================================================

// Open-Meteo の Web API から、config.h の緯度・経度の、今の天気を取得して out に入れる。
// 取得できたら true、失敗したら false を返す。
bool fetchWeather(Weather& out) {
  // ここを書く
  NOT_WRITTEN("Web APIから情報を取る");
  return false;
}

// ===============================================================
// 章「MQTTでデータを送る」
// ===============================================================

// この機器のトピックを作る。kind は "env"（測定値）"status"（状態）"cmd"（命令）のどれか。
// 例: m5iot/<グループ名>/<機器ID>/env
String topicFor(const char* kind) {
  // ここを書く
  NOT_WRITTEN("MQTTでデータを送る");
  return String();
}

// MQTTブローカーの場所を設定する。
void beginMqtt() {
  // ここを書く
  NOT_WRITTEN("MQTTでデータを送る");
}

// ブローカーにつながっていれば、届いたメッセージを処理して true を返す。
// 切れていたら、5秒ごとにつなぎ直しを試みる。つながったら true、だめなら false を返す。
bool keepMqtt() {
  // ここを書く
  NOT_WRITTEN("MQTTでデータを送る");
  return false;
}

// 測定値と知らせの種類を JSON にまとめて、topicFor("env") に送る。
// 最後の値がブローカーに残るよう、retain を付ける。送れたら true を返す。
bool publishReading(const Reading& reading, Alert alert) {
  // ここを書く
  NOT_WRITTEN("MQTTでデータを送る");
  return false;
}

// ===============================================================
// 章「ブラウザから操作する」
// ===============================================================

// ブラウザから届いた命令（JSON）に従って動く。
//   {"action": "beep"}                     … 音を鳴らす
//   {"action": "message", "text": "..."}   … 画面にメッセージを出す
// 知らない命令は、何もしない。
void handleCommand(const char* payload) {
  // ここを書く
  NOT_WRITTEN("ブラウザから操作する");
}

// ===============================================================
// 章「しきい値で知らせる」
// ===============================================================

// 測定値から、知らせの種類を決めて返す。current は今の知らせ。
// 知らせを出したあとは、しきい値から MARGIN だけ戻るまで解除しない（ヒステリシス）。
// 書くまでは、いつも Alert::None（知らせなし）を返す。
Alert judgeAlert(const Reading& reading, Alert current) {
  // ここを書く
  NOT_WRITTEN("しきい値で知らせる");
  return Alert::None;
}

// ===============================================================
// 章「電池で動かす」
// ===============================================================

// seconds 秒のあいだ、ディープスリープで眠る。
// 目が覚めると、setup() から始まる。
void sleepUntilNext(uint32_t seconds) {
  // ここを書く
  NOT_WRITTEN("電池で動かす");
}
