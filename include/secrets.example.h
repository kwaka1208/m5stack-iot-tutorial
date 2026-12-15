#pragma once
// ---------------------------------------------------------------
// secrets.example.h: 人に見せない設定の見本
//
// このファイルをコピーして secrets.h という名前にし、
// 自分の Wi-Fi などの情報を書き込みます（章「Wi-Fiにつなぐ」）。
// secrets.h は .gitignore で除外しているので、GitHub には上がりません。
// このファイル（見本）には、本物のパスワードを書かないでください。
// ---------------------------------------------------------------

// Wi-Fi（2.4GHz帯のもの）
#define WIFI_SSID "your-wifi-name"
#define WIFI_PASSWORD "your-wifi-password"

// MQTTブローカー（章「MQTTでデータを送る」）
// はじめは、誰でも使える公開ブローカーを使う。
// 章「IoTのセキュリティ」で、認証付きのブローカーに切り替える。
#define MQTT_HOST "broker.hivemq.com"
#define MQTT_PORT 1883
#define MQTT_USER ""
#define MQTT_PASSWORD ""
