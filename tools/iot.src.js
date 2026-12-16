// ---------------------------------------------------------------
// iot.js: ダッシュボードのうち、この本で書いていくファイル
//
// MQTTのトピックとメッセージの扱いを、ここに書きます。
// 画面の表示やブローカーへの接続は app.js が受け持ちます。
// まだ書いていない関数は、画面の上に「○○ をまだ書いていません」と表示されます。
// ---------------------------------------------------------------

// ===============================================================
// 第12章 ブラウザで見る
// ===============================================================

//@ block topicsToSubscribe
// グループの全員の測定値（env）と状態（status）を受け取るための、
// トピックの一覧（配列）を返す。
// 例: ['m5iot/<グループ名>/+/env', 'm5iot/<グループ名>/+/status']
//@ at start
function topicsToSubscribe(group) {
  // ここを書く
  notWritten('topicsToSubscribe', 'ブラウザで見る');
  return [];
}
//@ at dashboard
function topicsToSubscribe(group) {
  // + は「この1段は何でもよい」という意味（ワイルドカード）
  return [`m5iot/${group}/+/env`, `m5iot/${group}/+/status`];
}
//@ end

//@ block parseMessage
// 届いたメッセージを読み解いて、次の形のオブジェクトを返す。
//   { deviceId: 'a1b2c3', kind: 'env', data: { temperature: 23.4, ... } }
// トピックの形が違うときや、中身が JSON として読めないときは null を返す。
//@ at start
function parseMessage(topic, text) {
  // ここを書く
  notWritten('parseMessage', 'ブラウザで見る');
  return null;
}
//@ at dashboard
function parseMessage(topic, text) {
  // m5iot/<グループ名>/<機器ID>/<種類> を / で区切る
  const parts = topic.split('/');
  if (parts.length !== 4 || parts[0] !== 'm5iot') return null;
  const [, , deviceId, kind] = parts;

  let data;
  try {
    data = JSON.parse(text);
  } catch {
    return null;
  }
  if (data === null || typeof data !== 'object') return null;
  return { deviceId, kind, data };
}
//@ end

// ===============================================================
// 第13章 ブラウザから操作する
// ===============================================================

//@ block buildCommand
// 機器に送る命令を作る。送り先のトピックと、中身（JSON の文字列）を返す。
//   action が 'beep' のとき    … { "action": "beep" }
//   action が 'message' のとき … { "action": "message", "text": "..." }
// 返す形: { topic: 'm5iot/<グループ名>/<機器ID>/cmd', payload: '{"action":"beep"}' }
//@ at start
function buildCommand(group, deviceId, action, text) {
  // ここを書く
  notWritten('buildCommand', 'ブラウザから操作する');
  return null;
}
//@ at remote-control
function buildCommand(group, deviceId, action, text) {
  const command = { action };
  if (action === 'message') command.text = text;
  return {
    topic: `m5iot/${group}/${deviceId}/cmd`,
    payload: JSON.stringify(command),
  };
}
//@ end
