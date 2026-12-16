# M5Stack × IoT 環境モニター テンプレート

本「[環境モニター制作ではじめる M5Stack × IoT](https://books.crssrds.jp/m5stack-iot-tutorial/)」で使うテンプレートです。
部屋の温度・湿度・気圧を測る環境モニターを M5Stack で作りながら、IoT の基本を学びます。

画面の枠組みや機種の違いへの対応は用意してあり、本では `src/iot.cpp`（M5Stack）と `dashboard/iot.js`（ブラウザ）の空欄を、節ごとに書いていきます。

## 使い方

1. このページの **Use this template** → **Create a new repository** で、自分のリポジトリを作る
2. 自分のリポジトリをクローンして、VS Code（拡張機能 PlatformIO）で開く
3. PlatformIO で自分の機種の環境を選び、ビルドして書き込む
4. 画面に「○○ をまだ書いていません」と出れば準備完了。あとは本に沿って進める

詳しくは本の 1-3「開発環境を整える」と 1-4「テンプレートから始める」を見てください。

## 対応する機種

| 機種 | PlatformIO の環境 |
|---|---|
| M5Stack CoreS3 / CoreS3 SE | `m5stack-cores3` |
| M5Stack Core2 | `m5stack-core2` |
| M5Stack Basic | `m5stack-basic` |

センサーは **ENV III Unit**（SHT30 と QMP6988）か **ENV IV Unit**（SHT40 と BMP280）を、Grove 端子（ポートA・赤）につなぎます。どちらがつながっているかは、プログラムが気圧センサーのアドレスで見分けます。
操作はボタン A・B・C だけで行います。Core2 は画面の下のタッチ部分、CoreS3 は画面の下の端がボタンになります。

## ファイルの構成

| ファイル | 内容 | 本で書き換えるか |
|---|---|---|
| `src/iot.cpp` | M5Stack の処理のうち、本で書いていく部分 | **書く** |
| `src/main.cpp` | 画面の枠組みと、全体の流れ | 書き換えない |
| `include/iot.h` | `main.cpp` と `iot.cpp` の約束事（データの形と関数の名前） | 書き換えない |
| `include/config.h` | 名前・グループ名・場所・間隔など、自由に変えてよい設定 | 書き換える |
| `include/secrets.example.h` | Wi-Fi などの人に見せない設定の見本。`secrets.h` にコピーして使う | 書き換えない |
| `include/root_ca.h` | 暗号化した通信で使う証明書 | 書き換えない |
| `dashboard/` | ブラウザのダッシュボード。`iot.js` を本で書く | `iot.js` だけ書く |
| `answers/` | 各節の完成コード（`iot.cpp` と `iot.js`） | 書き換えない |
| `platformio.ini` | 機種とライブラリの設定 | 書き換えない |
| `tools/` | `answers/` を作るためのメンテナンス用のファイル | 書き換えない |

`include/secrets.h` は `.gitignore` で除外しているので、GitHub には上がりません。

## つまずいたとき・遅れたとき

`answers/<節>/iot.cpp` を `src/iot.cpp` に、`answers/<節>/iot.js` を `dashboard/iot.js` にコピーすると、その節を書き終えた状態から続けられます。
ワークショップで遅れたときも、この方法で追いつけます。

| フォルダー | 節 |
|---|---|
| `2-1-display-buttons` | 画面とボタン |
| `2-2-sensor` | センサーを読む |
| `2-3-non-blocking` | 止まらないプログラム |
| `3-1-wifi` | Wi-Fiにつなぐ |
| `3-2-web-api` | Web APIから情報を取る |
| `3-3-mqtt-publish` | MQTTでデータを送る |
| `4-1-dashboard` | ブラウザで見る |
| `4-2-remote-control` | ブラウザから操作する |
| `5-1-alert` | しきい値で知らせる |
| `5-2-battery` | 電池で動かす |
| `5-3-security` | IoTのセキュリティ |

`5-3-security` は、認証付きのブローカー（TLS）につなぐ版です。`secrets.h` もそれに合わせて書き換えてください。

## ダッシュボードを公開する

リポジトリの **Settings** → **Pages** で、Source を **Deploy from a branch**、Branch を `main` の `/ (root)` にすると、
`https://<ユーザー名>.github.io/<リポジトリ名>/dashboard/` でダッシュボードを開けます。
接続先やパスワードはダッシュボードの画面で入力し、そのブラウザの中にだけ保存されます（リポジトリには入りません）。

## 通信の形

| トピック | 向き | 中身の例 |
|---|---|---|
| `m5iot/<グループ名>/<機器ID>/env` | 機器 → ブラウザ | `{"temperature":23.4,"humidity":45.1,"pressure":1012.3,"alert":"none","time":1765900000}` |
| `m5iot/<グループ名>/<機器ID>/status` | 機器 → ブラウザ | `{"state":"online","name":"わたしの部屋"}`（`online` / `offline` / `sleeping`） |
| `m5iot/<グループ名>/<機器ID>/cmd` | ブラウザ → 機器 | `{"action":"beep"}` / `{"action":"message","text":"こんにちは"}` |

機器ID は MAC アドレスの下 6 桁です。同じテンプレートを何台に書き込んでも、トピックはぶつかりません。

## メンテナンス（テンプレートを直す人向け）

`src/iot.cpp`・`dashboard/iot.js`・`answers/` は、`tools/iot.src.cpp` と `tools/iot.src.js` から作っています。直接は編集せず、元原稿を直してから次のコマンドで作り直してください。

```bash
python3 tools/build_answers.py
```

GitHub Actions（`.github/workflows/build.yml`）で、元原稿と `answers/` が合っているか、テンプレートと各節の完成コードが 3 機種すべてでビルドできるかを確かめています。

## ライセンス

[MIT License](LICENSE)（© crossroads inc.）

使っているライブラリ: [M5Unified](https://github.com/m5stack/M5Unified)・[M5GFX](https://github.com/m5stack/M5GFX)・[M5Unit-ENV](https://github.com/m5stack/M5Unit-ENV)（MIT License）、[PubSubClient](https://github.com/knolleary/pubsubclient)（MIT License）、[ArduinoJson](https://arduinojson.org/)（MIT License）、[MQTT.js](https://github.com/mqttjs/MQTT.js)（MIT License）
