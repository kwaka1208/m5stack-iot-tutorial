// ---------------------------------------------------------------
// app.js: ダッシュボードの土台（画面の表示・ブローカーへの接続・設定の保存）
//
// この本では書き換えません。
// iot.js の関数を呼んでいる場所には「iot.js の○○」というコメントを付けています。
// ---------------------------------------------------------------

const SETTINGS_KEY = 'm5iot-dashboard';
const DEFAULT_URL = 'wss://broker.hivemq.com:8884/mqtt';
const HISTORY_LIMIT = 120; // グラフに残す点の数（30秒ごとなら1時間分）

const ALERT_LABELS = {
  dry: '乾燥しています',
  humid: '湿度が高めです',
  cold: '寒くなっています',
  hot: '暑くなっています',
};

const STATE_LABELS = {
  online: 'オンライン',
  offline: 'オフライン',
  sleeping: 'おやすみ中',
};

const els = {
  connection: document.getElementById('connection'),
  notWritten: document.getElementById('not-written'),
  settings: document.getElementById('settings'),
  form: document.getElementById('settings-form'),
  empty: document.getElementById('empty'),
  devices: document.getElementById('devices'),
  template: document.getElementById('device-template'),
};

let client = null;
let group = '';
const devices = new Map(); // 機器ID → 機器の情報

// ---------------------------------------------------------------
// 「まだ書いていません」の表示（iot.js の空欄から呼ばれる）
// ---------------------------------------------------------------
const CHAPTER_ORDER = { 'ブラウザで見る': 12, 'ブラウザから操作する': 13 };
const CHAPTER_LABEL = { 'ブラウザで見る': '4-1', 'ブラウザから操作する': '4-2' }; // 本の節番号
let notWrittenOrder = Infinity;
const reportedNotWritten = new Set();

function notWritten(functionName, chapter) {
  const order = CHAPTER_ORDER[chapter] ?? 99;
  const text = `iot.js の ${functionName} をまだ書いていません（${CHAPTER_LABEL[chapter] ?? ''} ${chapter}）`;
  if (!reportedNotWritten.has(functionName)) {
    reportedNotWritten.add(functionName);
    console.warn(text);
  }
  if (order >= notWrittenOrder) return;
  notWrittenOrder = order;
  els.notWritten.textContent = text;
  els.notWritten.hidden = false;
}

// ---------------------------------------------------------------
// 設定（このブラウザの localStorage にだけ保存する）
// ---------------------------------------------------------------
function loadSettings() {
  try {
    return { url: DEFAULT_URL, ...JSON.parse(localStorage.getItem(SETTINGS_KEY) || '{}') };
  } catch {
    return { url: DEFAULT_URL };
  }
}

function saveSettings(settings) {
  localStorage.setItem(SETTINGS_KEY, JSON.stringify(settings));
}

function fillForm(settings) {
  for (const name of ['url', 'group', 'username', 'password']) {
    els.form.elements[name].value = settings[name] || '';
  }
}

// ---------------------------------------------------------------
// 接続
// ---------------------------------------------------------------
function setConnection(state, text) {
  els.connection.dataset.state = state;
  els.connection.textContent = text;
  for (const button of els.devices.querySelectorAll('button')) {
    button.disabled = state !== 'connected';
  }
}

function connect(settings) {
  if (client) {
    client.end(true);
    client = null;
  }
  devices.clear();
  els.devices.replaceChildren();
  els.empty.hidden = false;
  group = settings.group;

  if (typeof mqtt === 'undefined') {
    setConnection('error', 'MQTT.js を読み込めませんでした');
    return;
  }

  setConnection('idle', '接続中…');
  client = mqtt.connect(settings.url, {
    clientId: `m5iot-dash-${Math.random().toString(16).slice(2, 10)}`,
    username: settings.username || undefined,
    password: settings.password || undefined,
    reconnectPeriod: 5000,
    connectTimeout: 10000,
  });

  client.on('connect', () => {
    setConnection('connected', `接続済み（グループ: ${group}）`);
    // iot.js の topicsToSubscribe: 受け取るトピック
    const topics = topicsToSubscribe(group);
    if (Array.isArray(topics) && topics.length > 0) {
      client.subscribe(topics, (error) => {
        if (error) console.error('subscribe に失敗しました', error);
      });
    }
  });
  client.on('reconnect', () => setConnection('idle', '再接続中…'));
  client.on('offline', () => setConnection('error', '切断されました'));
  client.on('error', (error) => {
    console.error(error);
    setConnection('error', `接続できません（${error.message}）`);
  });
  client.on('message', (topic, payload) => {
    // iot.js の parseMessage: 届いたメッセージを読み解く
    const message = parseMessage(topic, payload.toString());
    if (message) handleMessage(message);
  });
}

// ---------------------------------------------------------------
// 届いたメッセージを、機器の情報に反映する
// ---------------------------------------------------------------
function toNumber(value) {
  const number = Number(value);
  return Number.isFinite(number) ? number : null;
}

function shortText(value, max) {
  return typeof value === 'string' ? value.slice(0, max) : '';
}

function handleMessage({ deviceId, kind, data }) {
  if (typeof deviceId !== 'string' || !/^[0-9a-z-]{1,32}$/.test(deviceId)) return;
  const device = getDevice(deviceId);

  if (kind === 'env') {
    device.env = {
      temperature: toNumber(data.temperature),
      humidity: toNumber(data.humidity),
      pressure: toNumber(data.pressure),
      alert: shortText(data.alert, 16),
    };
    const time = toNumber(data.time);
    device.updatedAt = time ? new Date(time * 1000) : new Date();
    device.history.push({ temperature: device.env.temperature, humidity: device.env.humidity });
    if (device.history.length > HISTORY_LIMIT) device.history.shift();
  } else if (kind === 'status') {
    device.state = shortText(data.state, 16);
    const name = shortText(data.name, 40);
    if (name) device.name = name;
  } else {
    return;
  }
  renderDevice(device);
}

function getDevice(deviceId) {
  let device = devices.get(deviceId);
  if (device) return device;

  const element = els.template.content.firstElementChild.cloneNode(true);
  device = { id: deviceId, name: '', state: '', env: null, updatedAt: null, history: [], element };
  devices.set(deviceId, device);

  element.querySelector('.beep').addEventListener('click', () => sendCommand(device, 'beep'));
  element.querySelector('.device-actions').addEventListener('submit', (event) => {
    event.preventDefault();
    const input = element.querySelector('.message');
    const text = input.value.trim();
    if (!text) return;
    if (sendCommand(device, 'message', text)) input.value = '';
  });

  els.devices.append(element);
  els.empty.hidden = true;
  const connected = els.connection.dataset.state === 'connected';
  for (const button of element.querySelectorAll('button')) button.disabled = !connected;
  return device;
}

// ---------------------------------------------------------------
// 命令を送る
// ---------------------------------------------------------------
function sendCommand(device, action, text) {
  if (!client || !client.connected) return false;
  // iot.js の buildCommand: 送り先と中身を作る
  const command = buildCommand(group, device.id, action, text);
  if (!command || !command.topic) return false;
  client.publish(command.topic, command.payload);
  return true;
}

// ---------------------------------------------------------------
// 表示（届いた文字は、すべて textContent で入れる）
// ---------------------------------------------------------------
function formatValue(value, digits) {
  return value === null || value === undefined ? '--' : value.toFixed(digits);
}

function renderDevice(device) {
  const el = device.element;
  el.dataset.state = device.state || 'unknown';
  el.querySelector('.device-name').textContent = device.name || device.id;
  el.querySelector('.device-state').textContent = STATE_LABELS[device.state] || '';
  el.querySelector('.device-id').textContent = `ID: ${device.id}`;
  el.querySelector('.device-time').textContent = device.updatedAt
    ? `${device.updatedAt.toLocaleTimeString('ja-JP')} 更新`
    : '';

  const env = device.env || {};
  el.querySelector('.value-temperature').textContent = formatValue(env.temperature, 1);
  el.querySelector('.value-humidity').textContent = formatValue(env.humidity, 1);
  el.querySelector('.value-pressure').textContent = formatValue(env.pressure, 1);

  const alert = el.querySelector('.device-alert');
  const label = ALERT_LABELS[env.alert];
  alert.hidden = !label;
  alert.dataset.alert = env.alert || '';
  alert.textContent = label || '';

  drawChart(el.querySelector('.chart'), device.history);
}

function drawChart(canvas, history) {
  const ctx = canvas.getContext('2d');
  const { width, height } = canvas;
  const style = getComputedStyle(document.documentElement);
  ctx.clearRect(0, 0, width, height);

  ctx.strokeStyle = style.getPropertyValue('--line');
  ctx.lineWidth = 1;
  ctx.beginPath();
  ctx.moveTo(0, height - 0.5);
  ctx.lineTo(width, height - 0.5);
  ctx.stroke();

  if (history.length < 2) {
    ctx.fillStyle = style.getPropertyValue('--muted');
    ctx.font = '22px system-ui, sans-serif';
    ctx.fillText('データが2つ以上届くと、変化をグラフで表示します', 12, height / 2);
    return;
  }

  const series = [
    { key: 'temperature', color: style.getPropertyValue('--temperature') },
    { key: 'humidity', color: style.getPropertyValue('--humidity') },
  ];
  // 点が少ないうちは10点分の幅で描き、増えたら全体に広げる
  const step = width / (Math.max(history.length, 10) - 1);
  for (const { key, color } of series) {
    const values = history.map((point) => point[key]).filter((v) => v !== null);
    if (values.length < 2) continue;
    // それぞれの値の幅に合わせて、上下に余白を取る
    let min = Math.min(...values);
    let max = Math.max(...values);
    if (max - min < 2) {
      const middle = (max + min) / 2;
      min = middle - 1;
      max = middle + 1;
    }
    ctx.strokeStyle = color;
    ctx.lineWidth = 3;
    ctx.lineJoin = 'round';
    ctx.beginPath();
    let started = false;
    history.forEach((point, i) => {
      if (point[key] === null) return;
      const x = i * step;
      const y = height - 12 - ((point[key] - min) / (max - min)) * (height - 24);
      if (started) {
        ctx.lineTo(x, y);
      } else {
        ctx.moveTo(x, y);
        started = true;
      }
    });
    ctx.stroke();
  }
}

// ---------------------------------------------------------------
// はじめに
// ---------------------------------------------------------------
els.form.addEventListener('submit', (event) => {
  event.preventDefault();
  const data = new FormData(els.form);
  const settings = {
    url: data.get('url').trim(),
    group: data.get('group').trim(),
    username: data.get('username').trim(),
    password: data.get('password'),
  };
  saveSettings(settings);
  els.settings.open = false;
  connect(settings);
});

const initial = loadSettings();
fillForm(initial);
if (initial.group) {
  connect(initial);
} else {
  els.settings.open = true;
}

// まだ書いていない関数がないか、最初に一度だけ確かめる
topicsToSubscribe('check');
parseMessage('m5iot/check/000000/env', '{}');
buildCommand('check', '000000', 'beep');
