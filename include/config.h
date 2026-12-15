#pragma once
// ---------------------------------------------------------------
// config.h: 自由に変えてよい設定
//
// 人に見られて困る設定（Wi-Fiのパスワードなど）は、ここではなく
// secrets.h に書きます（章「Wi-Fiにつなぐ」）。
// ---------------------------------------------------------------

// 画面のいちばん上と、ダッシュボードに出す名前
#define DEVICE_NAME "わたしの部屋"

// グループ名。同じグループの機器は、ダッシュボードにまとめて表示される。
// 英小文字・数字・ハイフンで、ほかの人と重ならない名前にする（章「MQTTでデータを送る」）。
// ワークショップでは、講師から伝えられた名前にする。
#define GROUP_NAME "change-me"

// 外の天気を調べる場所の緯度・経度（章「Web APIから情報を取る」）。初期値は東京駅
#define LATITUDE 35.6812
#define LONGITUDE 139.7671

// 間隔（ミリ秒）。1000ミリ秒 = 1秒
#define MEASURE_INTERVAL_MS 5000UL    // 部屋を測る間隔
#define PUBLISH_INTERVAL_MS 30000UL   // 測定値を送る間隔
#define WEATHER_INTERVAL_MS 600000UL  // 外の天気を調べる間隔（10分）

// 知らせる範囲（章「しきい値で知らせる」）
#define TEMPERATURE_LOW 18.0f   // これ以下で「寒い」
#define TEMPERATURE_HIGH 28.0f  // これ以上で「暑い」
#define HUMIDITY_LOW 40.0f      // これ以下で「乾燥」
#define HUMIDITY_HIGH 60.0f     // これ以上で「湿度が高い」
#define TEMPERATURE_MARGIN 1.0f // 知らせを解除するまでの幅（℃）
#define HUMIDITY_MARGIN 3.0f    // 知らせを解除するまでの幅（%）

// 電池で動かす（章「電池で動かす」）
#define USE_DEEP_SLEEP false    // true にすると、送るたびに眠る
#define SLEEP_SECONDS 300       // 眠る時間（秒）
