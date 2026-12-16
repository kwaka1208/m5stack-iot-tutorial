#pragma once
// ---------------------------------------------------------------
// iot.h: main.cpp と iot.cpp の約束事
//
// main.cpp（用意済みの枠組み）と iot.cpp（この本で書くファイル）が
// やりとりするデータの形と、関数の名前をここで決めています。
// この本では書き換えません。
// ---------------------------------------------------------------
#include <Arduino.h>
#include <math.h>

// 部屋の測定値。読み取れなかった値は NAN（数ではない値）にしておく
struct Reading {
  float temperature = NAN;  // 温度（℃）
  float humidity = NAN;     // 湿度（%）
  float pressure = NAN;     // 気圧（hPa）
  bool ok = false;          // 読み取れたら true
};

// 外の天気
struct Weather {
  float temperature = NAN;  // 気温（℃）
  float humidity = NAN;     // 湿度（%）
  int code = -1;            // 天気の種類（WMOの天気コード）
  bool ok = false;          // 取得できたら true
};

// 知らせの種類（第14章）
enum class Alert { None, Dry, Humid, Cold, Hot };

// ボタンで何をするか（第6章）
enum class ButtonAction { None, NextPage, Beep, SendNow };

// ---------------------------------------------------------------
// main.cpp が用意している関数（iot.cpp から使ってよい）
// ---------------------------------------------------------------

// この機器のID。MACアドレスの下6桁（例: "a1b2c3"）
const char* deviceId();

// 知らせの種類を、送信用の短い英語にする（"none" "dry" "humid" "cold" "hot"）
const char* alertName(Alert alert);

// 画面のお知らせ欄に、しばらくメッセージを出す
void showMessage(const char* text);

// 「まだ書いていません」を画面に出す。iot.cpp の空欄で使っている
void notWritten(const char* function, const char* chapter);
#define NOT_WRITTEN(chapter) notWritten(__func__, chapter)

// ---------------------------------------------------------------
// iot.cpp に書く関数（main.cpp から呼ばれる）
// ---------------------------------------------------------------

// 第6章 画面とボタン
void drawReading(const Reading& reading, int x, int y);
ButtonAction checkButtons();
void beep();

// 第7章 センサーを読む
bool beginSensor();
bool readSensor(Reading& out);

// 第8章 止まらないプログラム
bool isTimeTo(uint32_t& last, uint32_t interval);

// 第9章 Wi-Fiにつなぐ
void beginWiFi();
bool keepWiFi();
void beginClock();

// 第10章 Web APIから情報を取る
bool fetchWeather(Weather& out);

// 第11章 MQTTでデータを送る
String topicFor(const char* kind);
void beginMqtt();
bool keepMqtt();
bool publishReading(const Reading& reading, Alert alert);

// 第13章 ブラウザから操作する
void handleCommand(const char* payload);

// 第14章 しきい値で知らせる
Alert judgeAlert(const Reading& reading, Alert current);

// 第15章 電池で動かす
void sleepUntilNext(uint32_t seconds);
