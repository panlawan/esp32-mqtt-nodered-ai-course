// ตั้งค่า WiFi ผ่านหน้าเว็บ (WiFi provisioning portal)
// ESP32 เปิด Access Point ของตัวเอง ผู้ใช้เอามือถือต่อเข้าไป
// เปิดหน้าเว็บ กดสแกน เลือกชื่อ WiFi ที่จะให้บอร์ดไปต่อ ใส่รหัส แล้วกดเชื่อมต่อ
// บอร์ดจำค่าไว้ในหน่วยความจำถาวร (NVS) เปิดเครื่องครั้งหน้าจะต่อเองโดยไม่ต้องเข้าหน้าเว็บอีก
//
// ทำไมต้องมีหน้านี้
//   โค้ด lab อื่นฝังชื่อและรหัส WiFi ไว้ในโค้ด ย้ายห้องทีไรต้องแก้โค้ดแล้วอัปโหลดใหม่
//   หน้านี้ให้เปลี่ยน WiFi หน้างานได้ด้วยมือถืออย่างเดียว
//
// เวลาที่ใช้     ประมาณ 30 นาที
// วงจร         ไม่ต้องต่ออะไรเพิ่ม ใช้ SW1 (GPIO15) บนแผงเป็นปุ่มล้างค่า
//               และ LED ที่ Do23 บอกสถานะ (กะพริบเร็ว = รอตั้งค่า, ติดค้าง = ต่อ WiFi แล้ว)
//
// วิธีใช้
//   1. อัปโหลด   pio run -e wifi_portal -t upload   แล้วเปิด   pio device monitor
//   2. มือถือต่อ WiFi ชื่อ ESP32-SETUP-xxxx  รหัส 12345678
//   3. หน้าเว็บมักเด้งขึ้นเอง ถ้าไม่เด้งให้เปิด http://192.168.4.1
//   4. กด "สแกน WiFi" เลือกชื่อ ใส่รหัส กด "เชื่อมต่อ"
//   5. หน้าเว็บจะบอกผลและ IP ที่บอร์ดได้รับ (หน้าต่างอนุกรมก็แสดงเหมือนกัน)
//   ล้างค่าที่จำไว้: กด SW1 ค้างไว้ตอนกด EN/รีเซ็ต จนกว่าหน้าต่างอนุกรมขึ้นว่าล้างค่าแล้ว
//
// เช็กพอยต์
//   - หน้าต่างอนุกรมขึ้น  "เปิดหน้าตั้งค่า AP: ESP32-SETUP-xxxx"   = ขั้นที่ 1 ผ่าน
//   - กดสแกนแล้วเห็นรายชื่อ WiFi พร้อมความแรงสัญญาณ                  = ขั้นที่ 4 ผ่าน
//   - หน้าเว็บขึ้น "เชื่อมต่อสำเร็จ IP ..." และ LED Do23 ติดค้าง         = ผ่านทั้งหมด
//   - กดรีเซ็ตบอร์ด หน้าต่างอนุกรมขึ้น "ต่อ WiFi ที่จำไว้สำเร็จ" โดยไม่เปิด AP = การจำค่าใช้ได้
//
// ปัญหาที่เจอบ่อย
//   | อาการ                                     | สาเหตุและวิธีแก้ |
//   | บูตทุกครั้งขึ้น "ล้างค่า WiFi ที่จำไว้แล้ว"     | จัมเปอร์ Jswitch ไม่ได้ต่อชิดด้านล่าง หรือ SW1 ค้าง ตรวจตาม PINMAP.md |
//   | หาชื่อ ESP32-SETUP ในมือถือไม่เจอ           | บอร์ดต่อ WiFi ที่จำไว้ได้แล้วจึงไม่เปิด AP ให้กด SW1 ค้างตอนรีเซ็ตเพื่อล้างค่า |
//   | มือถือต่อ AP แล้วเด้งออก / ขึ้นว่าไม่มีอินเทอร์เน็ต | ปกติ AP ของบอร์ดไม่มีเน็ต ให้กด "ใช้ต่อไป" หรือปิดข้อมูลมือถือชั่วคราว |
//   | กดเชื่อมต่อแล้วมือถือหลุดจาก AP สักครู่       | บอร์ดต้องย้ายช่องสัญญาณของ AP ไปตรงกับ WiFi ปลายทาง ต่อ AP ใหม่แล้วหน้าเว็บจะแสดงผล |
//   | สแกนไม่เจอ WiFi 5 GHz                      | ESP32 รับได้เฉพาะ 2.4 GHz เท่านั้น ให้เปิด hotspot แบบ 2.4 GHz |
//   | ขึ้นว่ารหัสผิด ทั้งที่พิมพ์ถูก              | ตัวพิมพ์เล็กใหญ่ต่างกัน และมือถือบางรุ่นใส่ช่องว่างท้ายคำให้เอง |
//
// ไลบรารี  WiFi, WebServer, DNSServer, Preferences มากับ core ทั้งหมด  ArduinoJson ใช้ตัวที่โปรเจกต์ตรึงไว้

#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <DNSServer.h>
#include <Preferences.h>
#include <ArduinoJson.h>

// ---------- ตั้งค่า ----------
const char* AP_PASS        = "12345678";   // WPA2 บังคับอย่างน้อย 8 ตัว ถ้าสั้นกว่านี้ AP จะไม่เปิด
const int   PIN_LED        = 23;           // Do23 มี LED บนแผง
const int   PIN_RESET      = 15;           // SW1 บนแผงเป็นแบบ active HIGH กดแล้วขาเป็น HIGH (ดู PINMAP.md)
const uint32_t CONNECT_TIMEOUT_MS = 15000; // รอต่อ WiFi นานสุดเท่านี้ เกินแล้วถือว่าล้มเหลว

// ---------- object ----------
WebServer   server(80);
DNSServer   dns;
Preferences prefs;

// สถานะของการเชื่อมต่อที่สั่งจากหน้าเว็บ หน้าเว็บจะถามค่านี้ซ้ำทุกวินาที
// ใช้ตัวแปรสถานะแทนการรอใน handler เพราะถ้า handler รอ 15 วินาที web server จะค้างทั้งตัว
enum ConnState { IDLE, CONNECTING, CONNECTED, FAILED };
ConnState connState = IDLE;
uint32_t  connStartMs = 0;
String    pendingSsid, pendingPass;
const char* failReason = "";               // เก็บสาเหตุไว้ตอนล้มเหลว เพราะหลัง disconnect สถานะจะกลายเป็นค่าอื่น
uint32_t  apOffAtMs = 0;                   // เวลาที่จะปิด AP หลังต่อสำเร็จ (0 = ยังไม่ตั้ง)
bool      portalOn = false;

// ---------- หน้าเว็บ ----------
// เก็บใน flash ด้วย PROGMEM (R"rawliteral(...)") จะได้ไม่กิน RAM และไม่ต้อง escape เครื่องหมายคำพูด
// รายชื่อ WiFi สร้างด้วย JavaScript จากข้อมูล JSON และใส่ผ่าน textContent
// เพื่อกันชื่อ WiFi แปลก ๆ ที่มี < > หรือเครื่องหมายคำพูดทำให้หน้าเว็บพัง
const char PAGE[] PROGMEM = R"rawliteral(<!DOCTYPE html>
<html lang="th"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>ตั้งค่า WiFi ESP32</title>
<style>
body{font-family:sans-serif;max-width:420px;margin:0 auto;padding:16px;background:#f4f5f7;color:#222}
h1{font-size:20px}
button{width:100%;padding:12px;font-size:16px;border:0;border-radius:8px;background:#1565c0;color:#fff;margin:6px 0}
button:disabled{background:#999}
.net{display:flex;justify-content:space-between;padding:12px;background:#fff;border-radius:8px;margin:6px 0;cursor:pointer;border:2px solid transparent}
.net.sel{border-color:#1565c0}
.sig{color:#666;font-size:13px}
input{width:100%;box-sizing:border-box;padding:10px;font-size:16px;margin:6px 0;border:1px solid #bbb;border-radius:8px}
#msg{padding:10px;border-radius:8px;margin-top:10px;background:#fff}
</style></head><body>
<h1>ตั้งค่า WiFi ให้ ESP32</h1>
<button id="scan" onclick="scan()">สแกน WiFi</button>
<div id="list"></div>
<input id="ssid" placeholder="ชื่อ WiFi (เลือกจากรายการหรือพิมพ์เอง)">
<input id="pass" type="password" placeholder="รหัสผ่าน (ว่างไว้ถ้าเป็น WiFi เปิด)">
<label><input type="checkbox" style="width:auto" onclick="pass.type=this.checked?'text':'password'"> แสดงรหัส</label>
<button id="go" onclick="go()">เชื่อมต่อ</button>
<div id="msg">ยังไม่ได้เชื่อมต่อ</div>
<script>
const $=id=>document.getElementById(id);
function bars(r){return r>-55?'แรงมาก':r>-67?'แรง':r>-75?'พอใช้':'อ่อน';}
async function scan(){
  $('scan').disabled=true;$('scan').textContent='กำลังสแกน... (ประมาณ 3 วินาที)';
  try{
    const r=await fetch('/scan');const nets=await r.json();
    const box=$('list');box.innerHTML='';
    if(!nets.length)box.textContent='ไม่พบ WiFi 2.4 GHz';
    nets.forEach(n=>{
      const d=document.createElement('div');d.className='net';
      const a=document.createElement('span');a.textContent=n.ssid+(n.open?'':'  (มีรหัส)');
      const b=document.createElement('span');b.className='sig';b.textContent=bars(n.rssi)+' '+n.rssi+' dBm';
      d.append(a,b);
      d.onclick=()=>{document.querySelectorAll('.net').forEach(x=>x.classList.remove('sel'));
        d.classList.add('sel');$('ssid').value=n.ssid;$('pass').value='';
        if(n.open)$('msg').textContent='WiFi นี้ไม่มีรหัส กดเชื่อมต่อได้เลย';else $('pass').focus();};
      box.append(d);
    });
  }catch(e){$('msg').textContent='สแกนไม่สำเร็จ ลองกดใหม่';}
  $('scan').disabled=false;$('scan').textContent='สแกน WiFi';
}
async function go(){
  const s=$('ssid').value;if(!s){$('msg').textContent='เลือกหรือพิมพ์ชื่อ WiFi ก่อน';return;}
  $('go').disabled=true;$('msg').textContent='กำลังเชื่อมต่อ '+s+' ...';
  const f=new URLSearchParams();f.append('ssid',s);f.append('pass',$('pass').value);
  try{await fetch('/connect',{method:'POST',body:f});}catch(e){}
  poll();
}
async function poll(){
  try{
    const st=await (await fetch('/status')).json();
    if(st.state=='connecting'){setTimeout(poll,1000);return;}
    if(st.state=='connected')$('msg').textContent='เชื่อมต่อสำเร็จ  '+st.ssid+'  IP '+st.ip+'  บอร์ดจำค่าไว้แล้ว AP นี้จะปิดเองใน 60 วินาที';
    else $('msg').textContent='เชื่อมต่อไม่สำเร็จ: '+st.reason+'  ตรวจรหัสแล้วลองใหม่';
  }catch(e){
    // ระหว่างบอร์ดย้ายช่องสัญญาณ มือถืออาจหลุดจาก AP ชั่วครู่ จึงถามซ้ำแทนการขึ้นว่าล้มเหลว
    $('msg').textContent='มือถือหลุดจาก AP ชั่วคราว ต่อ AP ใหม่แล้วรอสักครู่...';setTimeout(poll,2000);return;
  }
  $('go').disabled=false;
}
fetch('/status').then(r=>r.json()).then(st=>{if(st.state=='connected')$('msg').textContent='ตอนนี้ต่อ '+st.ssid+' อยู่  IP '+st.ip;});
</script></body></html>)rawliteral";

// ---------- ส่วนช่วย ----------
// เปลี่ยนรหัสเหตุผลของ WiFi ให้เป็นภาษาคน ผู้เรียนจะได้รู้ว่าผิดที่รหัสหรือหาสัญญาณไม่เจอ
const char* reasonText(wl_status_t s) {
  switch (s) {
    case WL_NO_SSID_AVAIL:  return "หาชื่อ WiFi นี้ไม่เจอ (อยู่ไกลไป หรือเป็น 5 GHz)";
    case WL_CONNECT_FAILED: return "รหัสผ่านไม่ถูกต้อง";
    case WL_DISCONNECTED:   return "หมดเวลารอ อาจเป็นรหัสผิดหรือสัญญาณอ่อน";
    default:                return "ไม่ทราบสาเหตุ";
  }
}

// ---------- handler ของ web server ----------
void handleRoot() {
  server.send_P(200, "text/html; charset=utf-8", PAGE);
}

void handleScan() {
  // สแกนแบบรอผล (blocking) ราว 2-3 วินาที ยอมได้เพราะมีผู้ใช้หน้าเว็บคนเดียว
  // ถ้ากำลังต่อ WiFi อยู่ห้ามสแกน เพราะการสแกนจะไปขัดจังหวะการต่อ
  if (connState == CONNECTING) {
    server.send(409, "application/json", "[]");
    return;
  }
  int n = WiFi.scanNetworks();
  Serial.printf("สแกนพบ %d เครือข่าย\n", n);

  // ชื่อเดียวกันอาจขึ้นหลายครั้ง (เราเตอร์หลายตัวในตึก) เก็บเฉพาะตัวที่สัญญาณแรงสุด
  DynamicJsonDocument doc(4096);
  JsonArray arr = doc.to<JsonArray>();
  for (int i = 0; i < n; i++) {
    String ssid = WiFi.SSID(i);
    if (ssid.length() == 0) continue;          // WiFi ที่ซ่อนชื่อ เลือกจากรายการไม่ได้ ให้พิมพ์เอง
    bool dup = false;
    for (JsonObject o : arr) {
      if (o["ssid"] == ssid) { dup = true; break; }
    }
    if (dup) continue;                          // scanNetworks เรียงจากแรงไปอ่อนอยู่แล้ว ตัวแรกจึงแรงสุด
    JsonObject o = arr.createNestedObject();
    o["ssid"] = ssid;
    o["rssi"] = WiFi.RSSI(i);
    o["open"] = (WiFi.encryptionType(i) == WIFI_AUTH_OPEN);
  }
  WiFi.scanDelete();                            // คืนหน่วยความจำที่ผลสแกนใช้
  String out;
  serializeJson(doc, out);
  server.send(200, "application/json", out);
}

void handleConnect() {
  pendingSsid = server.arg("ssid");
  pendingPass = server.arg("pass");
  if (pendingSsid.length() == 0) {
    server.send(400, "application/json", "{\"ok\":false}");
    return;
  }
  Serial.printf("สั่งต่อ WiFi: %s\n", pendingSsid.c_str());
  // ตอบหน้าเว็บก่อน แล้วค่อยเริ่มต่อใน loop()
  // ถ้าเริ่มต่อก่อนตอบ การย้ายช่องสัญญาณอาจทำให้คำตอบส่งไม่ถึงมือถือ
  server.send(200, "application/json", "{\"ok\":true}");
  WiFi.disconnect();
  WiFi.begin(pendingSsid.c_str(), pendingPass.c_str());
  connState   = CONNECTING;
  connStartMs = millis();
}

void handleStatus() {
  StaticJsonDocument<256> doc;
  if (connState == CONNECTING) {
    doc["state"] = "connecting";
  } else if (WiFi.status() == WL_CONNECTED) {
    doc["state"] = "connected";
    doc["ssid"]  = WiFi.SSID();
    doc["ip"]    = WiFi.localIP().toString();
  } else if (connState == FAILED) {
    doc["state"]  = "failed";
    doc["reason"] = failReason;
  } else {
    doc["state"] = "idle";
  }
  String out;
  serializeJson(doc, out);
  server.send(200, "application/json", out);
}

// ระบบมือถือแต่ละยี่ห้อยิงไปคนละ URL เพื่อตรวจว่ามีเน็ตไหม (เช่น /generate_204, /hotspot-detect.html)
// ตอบทุก URL ที่ไม่รู้จักด้วยการพาไปหน้าแรก มือถือจะเข้าใจว่าเป็น captive portal แล้วเด้งหน้าเว็บขึ้นมาเอง
void handleNotFound() {
  server.sendHeader("Location", "http://192.168.4.1/", true);
  server.send(302, "text/plain", "");
}

// ---------- เปิดและปิดหน้าตั้งค่า ----------
void startPortal() {
  // ใช้ AP_STA เพราะต้องเปิด AP ให้มือถือเข้า และสแกน/ต่อ WiFi ปลายทางไปพร้อมกัน
  WiFi.mode(WIFI_AP_STA);
  // ต่อท้ายชื่อด้วยเลขท้าย MAC ห้องอบรมมีหลายบอร์ด จะได้ไม่เห็นชื่อซ้ำกัน 20 ตัว
  char apName[32];
  uint64_t mac = ESP.getEfuseMac();
  snprintf(apName, sizeof(apName), "ESP32-SETUP-%04X", (uint16_t)(mac >> 32));
  WiFi.softAP(apName, AP_PASS);
  delay(100);                                   // รอให้ AP ได้ IP ก่อนเปิด DNS

  // DNS ตอบทุกชื่อโดเมนเป็น IP ของบอร์ด มือถือจึงถูกพามาที่หน้าตั้งค่าไม่ว่าจะพิมพ์อะไร
  dns.start(53, "*", WiFi.softAPIP());

  server.on("/",        HTTP_GET,  handleRoot);
  server.on("/scan",    HTTP_GET,  handleScan);
  server.on("/connect", HTTP_POST, handleConnect);
  server.on("/status",  HTTP_GET,  handleStatus);
  server.onNotFound(handleNotFound);
  server.begin();
  portalOn = true;

  Serial.printf("เปิดหน้าตั้งค่า AP: %s  รหัส: %s  เปิด http://%s\n",
                apName, AP_PASS, WiFi.softAPIP().toString().c_str());
}

void stopPortal() {
  server.stop();
  dns.stop();
  WiFi.softAPdisconnect(true);
  WiFi.mode(WIFI_STA);                          // เหลือแค่ต่อ WiFi ปลายทาง ประหยัดไฟและไม่มี AP ค้างให้คนอื่นเห็น
  portalOn = false;
  Serial.println("ปิดหน้าตั้งค่าแล้ว");
}

// ลองต่อ WiFi ที่จำไว้ ใช้ตอนเปิดเครื่อง คืนค่า true ถ้าต่อได้
bool connectSaved() {
  prefs.begin("wifi", true);                    // true = เปิดแบบอ่านอย่างเดียว
  String ssid = prefs.getString("ssid", "");
  String pass = prefs.getString("pass", "");
  prefs.end();
  if (ssid.length() == 0) {
    Serial.println("ยังไม่เคยตั้งค่า WiFi");
    return false;
  }
  Serial.printf("ลองต่อ WiFi ที่จำไว้: %s\n", ssid.c_str());
  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid.c_str(), pass.c_str());
  uint32_t t0 = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - t0 < CONNECT_TIMEOUT_MS) {
    delay(250);
    Serial.print(".");
  }
  Serial.println();
  if (WiFi.status() == WL_CONNECTED) {
    Serial.printf("ต่อ WiFi ที่จำไว้สำเร็จ  IP %s\n", WiFi.localIP().toString().c_str());
    return true;
  }
  Serial.println("ต่อ WiFi ที่จำไว้ไม่ได้ จะเปิดหน้าตั้งค่าแทน");
  return false;
}

// ---------- setup / loop ----------
void setup() {
  Serial.begin(115200);
  pinMode(PIN_LED, OUTPUT);
  // ใช้ pull-down ภายในเสริมตัวต้านทานดึงลงของแผง ถ้าเสียบบอร์ดเปล่าไม่มีแผง ขาจะไม่ลอยจนอ่านเป็นกดเอง
  // ห้ามใช้ INPUT_PULLUP เพราะสวิตช์แผงนี้ไม่ได้ต่อลง GND ขาจะอ่านได้ LOW ตลอดแล้วล้างค่าทุกครั้งที่บูต
  pinMode(PIN_RESET, INPUT_PULLDOWN);
  delay(200);

  // กด SW1 ค้างตอนเปิดเครื่อง = ล้างค่า WiFi ที่จำไว้ ใช้ตอนย้ายห้องหรือพิมพ์รหัสผิดแล้วบอร์ดจำไปแล้ว
  if (digitalRead(PIN_RESET) == HIGH) {
    prefs.begin("wifi", false);
    prefs.clear();
    prefs.end();
    Serial.println("ล้างค่า WiFi ที่จำไว้แล้ว");
  }

  if (!connectSaved()) startPortal();
}

void loop() {
  if (portalOn) {
    dns.processNextRequest();
    server.handleClient();
  }

  // ติดตามการต่อที่สั่งจากหน้าเว็บ โดยไม่หยุดรอ web server จึงยังตอบ /status ได้ตลอด
  if (connState == CONNECTING) {
    if (WiFi.status() == WL_CONNECTED) {
      connState = CONNECTED;
      // จำค่าไว้เฉพาะเมื่อต่อสำเร็จจริง รหัสผิดจะได้ไม่ถูกบันทึกทับค่าที่ใช้ได้
      prefs.begin("wifi", false);
      prefs.putString("ssid", pendingSsid);
      prefs.putString("pass", pendingPass);
      prefs.end();
      Serial.printf("เชื่อมต่อสำเร็จ  %s  IP %s  บันทึกค่าแล้ว\n",
                    pendingSsid.c_str(), WiFi.localIP().toString().c_str());
      apOffAtMs = millis() + 60000;             // เปิด AP ค้างไว้อีก 60 วินาที ให้หน้าเว็บอ่านผลทัน
    } else if (millis() - connStartMs > CONNECT_TIMEOUT_MS) {
      connState  = FAILED;
      failReason = reasonText(WiFi.status());
      Serial.printf("เชื่อมต่อไม่สำเร็จ: %s\n", failReason);
      WiFi.disconnect();                        // เลิกพยายามต่อ AP จะได้อยู่ช่องเดิมนิ่ง ๆ ให้มือถือ
    }
  }

  if (apOffAtMs && (int32_t)(millis() - apOffAtMs) >= 0) {
    apOffAtMs = 0;
    stopPortal();
  }

  // LED บอกสถานะโดยไม่ต้องดูหน้าต่างอนุกรม
  if (WiFi.status() == WL_CONNECTED) {
    digitalWrite(PIN_LED, HIGH);
  } else {
    digitalWrite(PIN_LED, (millis() / 150) % 2);  // กะพริบเร็ว = รอตั้งค่า
  }
}
