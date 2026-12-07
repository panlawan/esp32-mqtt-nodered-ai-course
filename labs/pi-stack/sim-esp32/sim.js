// บอร์ดจำลอง ESP32 ของโจทย์ตั้ง (บ่อพักน้ำพร้อมปั๊มระบาย)
// พูดภาษาเดียวกับ esp32-training/src/12_final_tank.cpp ทุกอย่าง  topic JSON คำสั่ง และรั้วความปลอดภัย
// ใช้ทดสอบเครื่องแม่ข่ายบน Raspberry Pi ได้ก่อนมีบอร์ดจริง หรือเพิ่มบอร์ดเสมือนหลายตัวให้แดชบอร์ดมีข้อมูล
//
// เปิด   docker compose --profile sim up -d      ปิด   docker compose stop sim-esp32
// ระดับน้ำจำลอง  น้ำไหลเข้าบ่อตลอดเวลา ปั๊มเปิดแล้วระดับลด จึงเห็นแถบไร้การตอบสนองของ Node-RED ทำงานจริง
const mqtt = require('mqtt');

const HOST = process.env.MQTT_HOST || 'mosquitto';
const DEVICE = process.env.DEVICE_ID || 'esp32-07';
const SITE = process.env.SITE || 'lab1';
const PASS = process.env.MQTT_PASS || '';
const INTERVAL = Number(process.env.INTERVAL_S || 5) * 1000;
const AI_URL = process.env.AI_URL || '';            // เช่น http://ollama:11434/api/chat  ว่าง = ไม่ใช้ AI
const AI_MODEL = process.env.AI_MODEL || 'qwen3:1.7b';
const base = `iot/${SITE}/${DEVICE}`;

let level = 40, setpoint = Number(process.env.SETPOINT || 60), pump = false, alarm = false;
let mode = 'net', by = 'boot', interval = INTERVAL, lastSwitch = 0, lastNet = Date.now();

const c = mqtt.connect(`mqtt://${HOST}:1883`, {
  username: DEVICE, password: PASS, clientId: `${DEVICE}-sim`, keepalive: 15,
  will: { topic: `${base}/status`, payload: 'offline', retain: true, qos: 1 },   // LWT เหมือนบอร์ดจริง
});

function localMode() { return !c.connected && Date.now() - lastNet > 30000; }

function setPump(on, who) {
  // รั้วความปลอดภัยของบอร์ด ทุกผู้สั่งต้องผ่านตรงนี้  (R9 ของโจทย์ตั้ง)
  if (!on && level >= 90) { on = true; who = 'fence-high'; }   // น้ำถึง 90 ต้องเปิดเสมอ
  if (on && level < 5) { on = false; who = 'fence-dry'; }     // ต่ำกว่า 5 ห้ามเปิด ปั๊มจะเดินตัวเปล่า
  // ห้ามสลับถี่กว่า 10 วินาที ไม่ว่าใครสั่ง ยกเว้นรั้วสองตัวบน (แบบเดียวกับ MIN_SWITCH_MS ในบอร์ดจริง)
  if (on !== pump && !who.startsWith('fence') && Date.now() - lastSwitch < 10000) return pump;
  if (on !== pump) { pump = on; by = who; lastSwitch = Date.now(); console.log(`pump ${on ? 'ON' : 'OFF'} by ${who}`); }
  return pump;
}

function telemetry() {
  // mode เป็นตัวพิมพ์เล็กเหมือน modeName() ในบอร์ดจริง Node-RED คุมปั๊มเฉพาะเมื่อ mode เท่ากับ net
  const doc = { id: DEVICE, level: +level.toFixed(1), setpoint, volt: +(level / 100 * 3.3).toFixed(3),
                out: pump ? 1 : 0, alarm: alarm ? 1 : 0, mode: localMode() ? 'local' : mode, by, rssi: -55 - Math.round(Math.random() * 8),
                uptime: Math.round(process.uptime()) };
  c.publish(`${base}/telemetry`, JSON.stringify(doc));
}

async function askAI(decide) {
  if (!AI_URL) return;
  const facts = `Sump pit level ${level.toFixed(0)}%, target ${setpoint}% (level is ${Math.abs(level - setpoint).toFixed(0)}% ` +
    `${level >= setpoint ? 'ABOVE' : 'BELOW'} target), drain pump is ${pump ? 'ON' : 'OFF'}, high alarm ${alarm ? 'ACTIVE' : 'off'}. `;
  const req = { model: AI_MODEL, stream: false, think: false, options: { num_predict: 80, temperature: 0 }, messages: [] };
  let prompt = facts;
  if (decide) {
    req.format = 'json';
    prompt += 'Rule: the drain pump removes water. If level is ABOVE target the pump should be ON, if BELOW target it should be OFF. ' +
              'Reply JSON {"pump":"ON" or "OFF","reason":"max 8 words"}';
  } else prompt += 'In ONE short English sentence under 15 words, advise the operator.';
  req.messages.push({ role: 'system', content: decide ? 'You control a sump pit drain pump. Reply with JSON only.' : 'You are a concise water utility assistant. Reply in English only.' });
  req.messages.push({ role: 'user', content: prompt });
  const askLevel = level, askPump = pump;
  try {
    const r = await fetch(AI_URL, { method: 'POST', headers: { 'Content-Type': 'application/json', Authorization: 'Bearer local' }, body: JSON.stringify(req) });
    const j = await r.json();
    const text = (j.message && j.message.content || '').trim();
    const out = { id: DEVICE, level: +askLevel.toFixed(1), setpoint, out: askPump ? 1 : 0, advice: text };
    if (decide) {
      let d = ''; try { d = String(JSON.parse(text).pump || '').toUpperCase(); } catch (e) {}
      if (d === 'ON' || d === 'OFF') {
        const applied = setPump(d === 'ON', 'ai');
        out.decision = d; out.applied = applied ? 'ON' : 'OFF';
        try { out.advice = JSON.parse(text).reason || text; } catch (e) {}
      }
    }
    c.publish(`${base}/ai`, JSON.stringify(out));
    console.log('AI', JSON.stringify(out));
  } catch (e) { console.log('AI error', e.message); }
}

c.on('connect', () => {
  console.log(`connected ${HOST} as ${DEVICE}`);
  c.publish(`${base}/status`, 'online', { retain: true, qos: 1 });
  c.subscribe(`${base}/cmd/#`);
  lastNet = Date.now();
});
c.on('error', (e) => console.log('mqtt error', e.message));
c.on('message', (topic, buf) => {
  const msg = buf.toString().trim().toLowerCase(); const cmd = topic.slice(base.length + 5);
  lastNet = Date.now();
  if (cmd === 'out') {
    if (mode === 'ai') return console.log('โหมด AI อยู่ ไม่รับ cmd/out');
    const on = ['1', 'on', 'true'].includes(msg) ? true : ['0', 'off', 'false'].includes(msg) ? false : null;
    // รายงานทันทีเฉพาะเมื่อปั๊มเปลี่ยนจริง ไม่งั้น Node-RED เห็นค่าเดิมแล้วส่งคำสั่งซ้ำวนไม่จบ
    if (on !== null) { const before = pump; setPump(on, 'net'); if (pump !== before) telemetry(); }
  } else if (cmd === 'interval') {
    const v = parseInt(msg, 10); if (v >= 1 && v <= 3600) interval = v * 1000;
  } else if (cmd === 'mode') {
    if (msg === 'ai' || msg === 'net') { mode = msg; console.log('mode', mode); telemetry(); }
  } else if (cmd === 'ask') askAI(false);
});

// ฟิสิกส์ของบ่อทุกหนึ่งวินาที  น้ำเข้าราว 0.6-1.0 ต่อวินาที ปั๊มสูบออก 2.2 ต่อวินาที
setInterval(() => {
  if (c.connected) lastNet = Date.now();   // นับเวลาขาดการติดต่อจากครั้งสุดท้ายที่ยังต่อ broker ไม่ใช่จากข้อความล่าสุด
  level += 0.6 + Math.random() * 0.4 - (pump ? 2.2 : 0);
  level = Math.max(0, Math.min(100, level));
  if (level >= 90) alarm = true; else if (level < 85) alarm = false;
  if (level >= 90 || level < 5) setPump(pump, 'fence');                // ให้รั้วตรวจซ้ำแม้ไม่มีใครสั่ง
  if (localMode()) {                                                     // โหมด LOCAL คุมเองเมื่อขาด broker
    if (level >= setpoint + 3) setPump(true, 'local'); else if (level <= setpoint - 3) setPump(false, 'local');
  }
}, 1000);

let lastPub = 0;
setInterval(() => { if (c.connected && Date.now() - lastPub >= interval) { lastPub = Date.now(); telemetry(); } }, 250);
setInterval(() => { if (mode === 'ai' && c.connected) askAI(true); }, 30000);
