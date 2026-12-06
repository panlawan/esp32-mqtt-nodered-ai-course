# บทที่ 7 Node-RED รับค่าแล้วเก็บลง InfluxDB และ CSV

flow ตั้งต้นที่ `setup.sh` deploy ให้ทำทุกอย่างในบทนี้ไว้แล้ว บทนี้อธิบายทีละส่วน และบอกวิธีสร้างเองตั้งแต่ศูนย์

![flow ของชุด pi-stack](images/nodered-editor.png)

## 7.1 เส้นทางของข้อมูลใน flow

```
mqtt in (iot/lab1/+/telemetry) -> json -> แยกค่าออกเป็นสาย -> เกจ กราฟ ข้อความ (แผงควบคุม)
                                    |                     -> ควบคุมอัตโนมัติ -> mqtt out (cmd/out)
                                    +-> เตรียมแถว CSV -> file (/data/csv/telemetry-วันที่.csv)
                                    +-> แปลงเป็น line protocol -> http request (InfluxDB) -> แจ้งเมื่อไม่ใช่ 204
http in (POST /api/pump) -> ตรวจกุญแจ -> mqtt out (cmd/out หรือ cmd/mode)
                                     -> http response
```

| กลุ่ม | โหนด | หน้าที่ |
|---|---|---|
| รับ | `mqtt in` topic `iot/lab1/+/telemetry` | เครื่องหมาย `+` แทนชื่ออุปกรณ์ใดก็ได้ บอร์ดใหม่จึงเข้ามาเองไม่ต้องแก้ flow |
| รับ | `json` | แปลงข้อความเป็น object |
| เก็บ | `เตรียมแถว CSV` + `file` | เขียนลงไฟล์วันละไฟล์ |
| เก็บ | `แปลงเป็น line protocol` + `http request` | เขียนลง InfluxDB |
| ควบคุม | `ควบคุมอัตโนมัติ` | แถบไร้การตอบสนอง +-3 ส่งคำสั่งเฉพาะตอนสถานะต้องเปลี่ยน และเฉพาะโหมด net |
| API | `http in` `/api/pump` | ช่องทางให้ Grafana หรือระบบอื่นสั่งงาน |

## 7.2 ต่อ MQTT

ดับเบิลคลิกโหนด `telemetry ทุกบอร์ด` แล้วกดดินสอข้าง Server จะเห็นค่าตั้งของ broker

| ช่อง | ค่า | เหตุผล |
|---|---|---|
| Server | `mosquitto` | ชื่อบริการใน compose |
| Port | `1883` | |
| Client ID | ว่าง | ให้ Node-RED สุ่มเอง ถ้าตั้งซ้ำกับเครื่องอื่น broker จะเตะตัวเก่าออก |
| Security > Username | `${MQTT_USER}` | อ่านจากตัวแปรสภาพแวดล้อม ไม่ต้องพิมพ์รหัสลง flow |
| Security > Password | `${MQTT_PASS}` | เช่นกัน |

ใต้โหนดต้องขึ้นจุดเขียว `connected`

## 7.3 เก็บลง InfluxDB

### ทำไมเก็บแบบ line protocol ผ่าน HTTP

InfluxDB 2 รับข้อมูลที่ `POST /api/v2/write` ในรูปแบบข้อความบรรทัดเดียว เรียกว่า line protocol

```
tank,device=esp32-07,site=lab1 level=63.1,setpoint=60,volt=2.082,pump=1i,alarm=0i,rssi=-58i,mode="net" 1765036812345
|    |                         |                                                                 |
|    tag (ใช้กรอง)              field (ค่าที่วัด)                                                    เวลา มิลลิวินาที
measurement
```

- **tag** ใช้กับสิ่งที่ใช้ค้นหาหรือแยกกลุ่ม คืออุปกรณ์และไซต์ ค่าไม่ควรเปลี่ยนบ่อย
- **field** คือค่าที่วัด เลขจำนวนเต็มต่อท้ายด้วย `i` ข้อความต้องอยู่ในเครื่องหมายคำพูด
- เก็บ `mode` เป็น field ไม่ใช่ tag เพราะ tag ที่เปลี่ยนค่าบ่อยจะทำให้กราฟแตกเป็นหลายเส้น

ใช้โหนด `http request` ธรรมดาแทนโหนดเสริม เพื่อให้เห็นชัดว่าข้อมูลเข้าฐานข้อมูลอย่างไร และไม่ต้องติดตั้งอะไรเพิ่ม

### โค้ดในโหนด function `แปลงเป็น line protocol`

```javascript
const p = msg.payload;
if (!p || typeof p.level !== 'number') return null;
const site = (msg.topic || '').split('/')[1] || 'lab1';
const f = [`level=${p.level}`, `setpoint=${p.setpoint}`];
if (typeof p.volt === 'number')  f.push(`volt=${p.volt}`);
if (typeof p.out === 'number')   f.push(`pump=${p.out}i`);
if (typeof p.alarm === 'number') f.push(`alarm=${p.alarm}i`);
if (typeof p.rssi === 'number')  f.push(`rssi=${p.rssi}i`);
if (p.mode) f.push(`mode="${p.mode}"`);
const tags = `device=${p.id || 'unknown'},site=${site}`;
msg.payload = `tank,${tags} ${f.join(',')} ${Date.now()}`;
msg.url = `${env.get('INFLUX_URL')}/api/v2/write?org=${encodeURIComponent(env.get('INFLUX_ORG'))}` +
          `&bucket=${encodeURIComponent(env.get('INFLUX_BUCKET'))}&precision=ms`;
msg.headers = { 'Authorization': `Token ${env.get('INFLUX_TOKEN')}`, 'Content-Type': 'text/plain; charset=utf-8' };
return msg;
```

โหนด `http request` ตั้ง Method เป็น POST และปล่อย URL ว่าง (ใช้ `msg.url`)
InfluxDB ตอบ 204 เมื่อสำเร็จ โหนด switch `ไม่ใช่ 204` ส่งต่อเฉพาะกรณีผิดพลาดไปแสดงที่ debug จึงไม่รก

### ดูข้อมูลใน InfluxDB

เข้า `http://<ไอพี Pi>:8086` > Data Explorer > Script Editor วางคิวรีนี้แล้วกด Submit

```flux
from(bucket: "tank")
|> range(start: -15m)
|> filter(fn: (r) => r._measurement == "tank" and (r._field == "level" or r._field == "setpoint"))
|> group(columns: ["_field"])
```

![InfluxDB Data Explorer](images/influx-explorer.png)

### ทางเลือก โหนดสำเร็จรูป

ถ้าชอบตั้งค่าผ่านหน้าจอมากกว่าเขียน function ติดตั้ง `node-red-contrib-influxdb` จากเมนู Manage palette
เลือก Version เป็น 2.0 ใส่ URL `http://influxdb:8086` และ Token แล้วส่ง `msg.payload` เป็น object ของ field กับ `msg.measurement`
ผลลัพธ์ในฐานข้อมูลเหมือนกัน

## 7.4 เก็บลง CSV

CSV เปิดด้วย Excel ได้ทันที เหมาะส่งให้คนที่ไม่ใช้ฐานข้อมูล แยกไฟล์รายวันเพื่อไม่ให้ไฟล์โตไม่สิ้นสุด

```javascript
const p = msg.payload;
if (!p || typeof p.level !== 'number') return null;
const now = new Date();
const day = now.toLocaleDateString('sv-SE', { timeZone: 'Asia/Bangkok' });   // 2026-12-06
msg.filename = `/data/csv/telemetry-${day}.csv`;
msg.payload = `${now.toISOString()},${p.id},${p.level},${p.setpoint},${p.volt},${p.out},${p.alarm ?? ''},${p.mode ?? ''}\n`;
return msg;
```

โหนด `file` ตั้ง Filename เป็น `msg.filename` Action เป็น append to file และติ๊ก Create directory if it doesn't exist

ไฟล์อยู่บน Pi ที่ `labs/pi-stack/nodered/data/csv/` คอลัมน์คือ เวลา(UTC) อุปกรณ์ ระดับ ค่าตั้ง แรงดัน ปั๊ม ไซเรน โหมด

```
2026-12-06T15:00:23.353Z,esp32-07,85,60,2.806,0,0,net
2026-12-06T15:00:28.476Z,esp32-07,88.8,60,2.931,0,0,net
```

คัดลอกมาคอมพิวเตอร์ด้วย `scp pi@iot-pi.local:~/esp32-mqtt-nodered-ai-course/labs/pi-stack/nodered/data/csv/*.csv .`

## 7.5 ทางเลือกอื่นในการเก็บข้อมูล

| ที่เก็บ | เหมาะกับ | โหนดที่ใช้ |
|---|---|---|
| InfluxDB (บทนี้) | ข้อมูลตามเวลา กราฟย้อนหลัง | http request หรือ node-red-contrib-influxdb |
| CSV (บทนี้) | ส่งต่อให้ Excel เก็บสำรองง่ายๆ | file |
| SQLite | ตารางเหตุการณ์ เช่น บันทึกการสั่งปั๊ม ใครสั่ง เมื่อไร | node-red-node-sqlite |
| Google Sheets | ให้คนนอกดูได้ทันทีโดยไม่ต้องเข้าระบบ | node-red-contrib-google-sheets |

## 7.6 สร้างเองตั้งแต่ศูนย์ (แบบฝึก)

1. สร้างแท็บใหม่ ลาก `mqtt in` ตั้ง topic `iot/lab1/+/telemetry` เลือก broker เดิม
2. ลาก `json` ต่อท้าย แล้ว `debug` กด Deploy ต้องเห็น object ในแถบ debug ทางขวา
3. ลาก `function` วางโค้ดหัวข้อ 7.3 ต่อด้วย `http request` (POST) และ `debug` ที่แสดง `msg.statusCode` กด Deploy ต้องเห็น 204
4. ลาก `function` วางโค้ดหัวข้อ 7.4 ต่อด้วย `file` ตั้งตามหัวข้อ 7.4 กด Deploy แล้วตรวจไฟล์บน Pi
5. ลบแท็บทดลองเมื่อเสร็จ เพื่อไม่ให้ข้อมูลถูกเขียนซ้ำสองครั้ง
