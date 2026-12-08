# บทที่ 8 แดชบอร์ดที่สั่งงานกลับได้ ทั้ง Node-RED และ Grafana

ระบบนี้มีแดชบอร์ดสองแบบ ใช้คนละงาน

| | Node-RED Dashboard (`/ui`) | Grafana (`:3000`) |
|---|---|---|
| เหมาะกับ | ผู้ควบคุมหน้างาน สั่งงานทันที บนมือถือ | ดูแนวโน้มย้อนหลัง รายงาน ผู้บริหาร |
| ข้อมูลที่แสดง | ค่าล่าสุดที่วิ่งผ่าน flow (กราฟเก็บในหน่วยความจำ 1 ชั่วโมง) | ทุกอย่างใน InfluxDB เลือกช่วงเวลาได้ถึง 90 วัน |
| การสั่งงาน | สวิตช์ แถบเลื่อน ปุ่ม ส่งเข้า MQTT ตรง | ปุ่มผ่านปลั๊กอิน Business Forms เรียก API ของ Node-RED |

## 8.1 Node-RED Dashboard

เปิด `http://<ไอพี Pi>:1880/ui` ใส่ผู้ใช้ `operator` และ `UI_PASS`

![แผงควบคุม Node-RED บนคอมพิวเตอร์](images/nodered-dashboard.png)

| ส่วน | ทำอะไร | ส่งไปที่ |
|---|---|---|
| เกจ ระดับ (P1) | ระดับน้ำล่าสุด | |
| กราฟระดับและค่าตั้ง | 1 ชั่วโมงล่าสุด | |
| สวิตช์เอาต์พุต Do23 | เปิดปิดปั๊มด้วยมือ | `cmd/out` |
| รอบส่งข้อมูล | ปรับรอบ telemetry | `cmd/interval` |
| ขอคำแนะนำจาก AI | ให้บอร์ดถาม AI หนึ่งครั้ง | `cmd/ask` |
| ให้ AI ตัดสินใจสั่งปั๊ม | สลับโหมด ai / net | `cmd/mode` |
| สถานะอุปกรณ์ | online/offline โหมด ผู้สั่งล่าสุด ความแรงสัญญาณ เหตุการณ์ล่าสุด คำแนะนำของ AI | |

หน้าเดียวกันปรับขนาดให้มือถือเอง เปิดในวง Wi-Fi บ้านได้ทันที หรือจากข้างนอกผ่าน Tailscale ที่ `https://iot-pi.<tailnet>.ts.net:8443/ui` (บทที่ 5 หัวข้อ 5.3)

![แผงควบคุมบนมือถือ](images/nodered-dashboard-mobile.png)

### สวิตช์บอกสถานะจริงของบอร์ด

สวิตช์ทั้งสองตัวรับค่าย้อนกลับจากโหนด `สะท้อนสถานะบอร์ดกลับไปที่สวิตช์` ซึ่งอ่าน `out` และ `mode` จาก telemetry
สวิตช์ตั้ง passthru ปิด และ decouple เป็น "icon shows state of the input" จึงขยับตามบอร์ดโดยไม่ส่งคำสั่งซ้ำ
ถ้าไม่ตั้งแบบนี้ สวิตช์จะค้างค่าที่ผู้ใช้กดครั้งล่าสุด ทั้งที่แถบไร้การตอบสนอง รั้ว หรือ AI เปลี่ยนปั๊มไปแล้ว

### ทำไมสวิตช์ปั๊มบางครั้งดีดกลับเอง

ในโหมด net ถ้าระดับน้ำอยู่นอกแถบ (สูงกว่าค่าตั้ง +3 หรือต่ำกว่า -3) ตรรกะควบคุมอัตโนมัติจะสั่งกลับทันทีเมื่อข้อมูลรอบถัดไปมาถึง
นี่คือพฤติกรรมที่ถูกต้อง สั่งด้วยมือได้ผลเฉพาะตอนระดับอยู่ในแถบ ถ้าต้องการคุมเองตลอด ให้ปิดโหนด `ควบคุมอัตโนมัติ` ใน flow

### กดสวิตช์หรือปุ่มรัวแล้วปั๊มไม่เปลี่ยน

บอร์ดห้ามปั๊มสลับถี่กว่า 10 วินาที ไม่ว่าใครสั่ง (ยกเว้นรั้วน้ำสูงและน้ำแห้ง) เพื่อถนอมมอเตอร์และคอนแทคเตอร์ของปั๊มจริง
กดเปิดแล้วกดปิดภายใน 10 วินาที บอร์ดจะไม่ทำตามคำสั่งที่สอง หน้าต่างอนุกรมพิมพ์ `ไม่เปลี่ยนปั๊ม (สลับถี่เกิน 10 วินาที หรือรั้วกันไว้)`
และสวิตช์บนแผงจะดีดกลับไปตรงกับสถานะจริงเมื่อข้อมูลรอบถัดไปมาถึง รอครบ 10 วินาทีแล้วกดใหม่

ผลทดสอบจริง กดเปิดปิดสลับกันหกครั้ง ห่างกันครั้งละหนึ่งวินาที

```
22.7 รับคำสั่ง out = 1
22.7 ปั๊ม ON โดย net
23.6 รับคำสั่ง out = 0
23.6 ไม่เปลี่ยนปั๊ม (สลับถี่เกิน 10 วินาที หรือรั้วกันไว้)
...
40.2 รับคำสั่ง out = 0
40.2 ปั๊ม OFF โดย net          <- ตรรกะควบคุมอัตโนมัติสั่งซ้ำหลังพ้น 10 วินาที
```

ข้อควรรู้สำหรับผู้ที่เขียน flow เอง ถ้าโหนดควบคุมส่งคำสั่งทุกครั้งที่ได้ telemetry และบอร์ดตอบ telemetry ทันทีทุกครั้งที่ได้คำสั่ง
สองฝั่งจะส่งหากันวนไม่จบเมื่อบอร์ดปฏิเสธคำสั่ง ระหว่างทดสอบคู่มือนี้เคยเกิดจริง 150 คำสั่งใน 8 วินาที
ชุดนี้กันไว้สองชั้น บอร์ดรายงานทันทีเฉพาะเมื่อปั๊มเปลี่ยนจริง และโหนด `ควบคุมอัตโนมัติ` ไม่ส่งคำสั่งเดิมซ้ำภายใน 5 วินาที

### เพิ่ม widget เอง

1. ในหน้าแก้ไข ลากโหนดจากหมวด dashboard ทางซ้าย (gauge chart switch button slider text)
2. ดับเบิลคลิกแล้วเลือก Group ที่จะวาง (ค่าที่วัดได้ ควบคุม สถานะอุปกรณ์)
3. ถ้าเป็นตัวสั่งงาน ให้ตั้ง Topic เป็น `iot/lab1/esp32-07/cmd/...` แล้วต่อเข้าโหนด `ส่งคำสั่งลงบอร์ด`
4. Deploy แล้วรีเฟรชหน้า `/ui`

## 8.2 Grafana

เปิด `http://<ไอพี Pi>:3000` ล็อกอินด้วย `admin` แล้วไปที่ Dashboards > IoT > บ่อพักน้ำ ระดับและการควบคุมปั๊ม

![แดชบอร์ด Grafana](images/grafana-dashboard.png)

| แผง | คิวรี | หมายเหตุ |
|---|---|---|
| ระดับน้ำ (เกจ) | field `level` ค่าล่าสุด | แถบสี ส้มที่ 70 แดงที่ 90 |
| ปั๊ม ไซเรนน้ำสูง | field `pump` `alarm` ค่าล่าสุด | แปลง 0/1 เป็นข้อความด้วย Value mappings |
| ค่าตั้ง สัญญาณ Wi-Fi | field `setpoint` `rssi` | |
| กราฟระดับเทียบค่าตั้ง | `level` `setpoint` เฉลี่ยตามช่วง และ `pump` แบบขั้นบันไดแกนขวา | เห็นแถบไร้การตอบสนองทำงานเป็นฟันเลื่อยรอบค่าตั้ง |
| สั่งงานปั๊ม | ปุ่มสี่ปุ่ม | หัวข้อ 8.3 |

ตัวเลือก **อุปกรณ์** ด้านบนดึงรายชื่อจาก tag `device` ใน InfluxDB เพิ่มบอร์ดใหม่แล้วชื่อจะขึ้นเอง

### คิวรีของแผงกราฟ (ภาษา Flux)

```flux
from(bucket: "tank")
  |> range(start: v.timeRangeStart, stop: v.timeRangeStop)
  |> filter(fn: (r) => r._measurement == "tank" and r.device == "${device}" and r._field == "level")
  |> group()
  |> aggregateWindow(every: v.windowPeriod, fn: mean, createEmpty: false)
  |> keep(columns: ["_time", "_value"])
  |> rename(columns: {_value: "level"})
```

`v.timeRangeStart` `v.windowPeriod` คือช่วงเวลาที่เลือกบนแดชบอร์ด Grafana แทนค่าให้เอง
`aggregateWindow` ลดจำนวนจุดเมื่อดูช่วงยาว กราฟ 30 วันจึงไม่หน่วง

### สร้างแผงเองตั้งแต่ศูนย์

1. บนแดชบอร์ด กด Edit > Add > Visualization เลือก data source `InfluxDB`
2. วางคิวรีข้างบน เปลี่ยน `level` เป็น field ที่ต้องการ
3. เลือกชนิดกราฟทางขวา (Time series Gauge Stat) ตั้ง Unit เป็น Percent (0-100)
4. กด Save dashboard

แดชบอร์ดที่มากับชุดนี้โหลดจากไฟล์ `grafana/dashboards/tank.json` ถ้าแก้ในหน้าเว็บแล้วอยากเก็บถาวร ให้กด Export > Export as JSON แล้วบันทึกทับไฟล์ `grafana/tank.template.json` (แทนที่อยู่ Node-RED และกุญแจด้วย `__NODERED_PUBLIC_URL__` `__CONTROL_KEY__` ก่อน)

## 8.3 ปุ่มสั่งปั๊มบน Grafana

Grafana ไม่รู้จัก MQTT จึงสั่งบอร์ดตรงไม่ได้ ชุดนี้ให้ Node-RED เป็นประตูกลาง

```
ปุ่มบน Grafana (เบราว์เซอร์) --POST /api/pump + X-Api-Key--> Node-RED --MQTT cmd/out--> ESP32
```

กดปุ่มแล้วจะเห็นแถบแจ้ง "สั่งแล้ว" พร้อม topic และค่าที่ส่ง

![กดปุ่มเปิดปั๊มบน Grafana](images/grafana-button-clicked.png)

### API ของ Node-RED

```
POST http://<ไอพี Pi>:1880/api/pump
Content-Type: application/json
X-Api-Key: <CONTROL_KEY>

{"device":"esp32-07","pump":1}       เปิดปั๊ม  (0 = ปิด)
{"device":"esp32-07","mode":"ai"}    ให้ AI ตัดสินใจ  ("net" = กลับโหมด Node-RED)
```

ตอบ `{"ok":true,"topic":"iot/lab1/esp32-07/cmd/out","value":"1"}` เมื่อสำเร็จ กุญแจผิดได้ 401 ค่าไม่ถูกต้องได้ 400
ลองจากบรรทัดคำสั่ง

```bash
curl -X POST http://192.168.1.50:1880/api/pump -H 'Content-Type: application/json' \
     -H "X-Api-Key: $CONTROL_KEY" -d '{"device":"esp32-07","pump":1}'
```

API เดียวกันนี้ใช้กับระบบอื่นได้ เช่น Home Assistant ทางลัดบนมือถือ หรือสคริปต์ตั้งเวลา

### ปุ่มสร้างอย่างไร

แผง "สั่งงานปั๊ม" ใช้ปลั๊กอิน Business Forms มีองค์ประกอบชนิด Button สี่ตัว แต่ละตัวมีโค้ดที่รันในเบราว์เซอร์เมื่อกด

![หน้าแก้ไขแผง Business Forms](images/grafana-form-edit.png)

```javascript
const device = context.grafana.templateService.replace('${device}');
const body = Object.assign({ device }, {"pump": 1});
fetch('http://192.168.1.50:1880/api/pump', {
  method: 'POST',
  headers: { 'Content-Type': 'application/json', 'X-Api-Key': '<CONTROL_KEY>' },
  body: JSON.stringify(body),
}).then((r) => r.json()).then((j) => {
  if (j.ok) context.grafana.notifySuccess(['สั่งแล้ว', j.topic + ' = ' + j.value]);
  else context.grafana.notifyError(['ไม่สำเร็จ', j.error || 'unknown']);
}).catch((e) => context.grafana.notifyError(['ติดต่อ Node-RED ไม่ได้', String(e)]));
```

สร้างปุ่มเพิ่มเอง Edit แผง > Form Elements > Add element เลือก Type เป็น Button ใส่ข้อความบนปุ่ม แล้ววางโค้ดข้างบนในช่อง Code to execute for button

**ข้อจำกัดที่ต้องรู้**
- กุญแจ `X-Api-Key` อยู่ในแดชบอร์ด ผู้ที่แก้แดชบอร์ดได้จะเห็นกุญแจ ให้สิทธิ์ Editor เฉพาะผู้ดูแล ผู้ใช้ทั่วไปให้สิทธิ์ Viewer
- เบราว์เซอร์ของผู้กดต้องเข้าถึง `NODERED_PUBLIC_URL` ได้ ในบ้านใช้ไอพี จากข้างนอกใช้ `https://iot-pi.<tailnet>.ts.net:8443` ของ Tailscale (บทที่ 5 หัวข้อ 5.3 ขั้นที่ 5) หรือที่อยู่ Cloudflare Tunnel ถ้าใช้ระดับ 3b (หัวข้อ 5.6) หน้า Grafana เปิดเป็น https ที่อยู่นี้จึงต้องเป็น https ด้วย มิฉะนั้นเบราว์เซอร์บล็อก (mixed content)
- Node-RED เปิด CORS ให้ `/api/pump` ใน `settings.js` แล้ว (`httpNodeCors`) เบราว์เซอร์จึงเรียกข้ามจาก Grafana ได้

## 8.4 แจ้งเตือน

ทางเลือกที่ทำต่อได้
- **Grafana Alerting** Alerting > Alert rules > New alert rule เงื่อนไข `level` มากกว่า 90 นาน 1 นาที ส่งไปอีเมล Telegram หรือ webhook ผ่าน Contact points (LINE Notify ปิดบริการไปแล้วตั้งแต่ปี 2568 ถ้าต้องการ LINE ให้ใช้ LINE Messaging API ผ่าน webhook)
- **Node-RED** เพิ่มโหนด switch ต่อจาก `JSON เป็น object` กรอง `alarm == 1` แล้วต่อโหนด delay (จำกัด 1 ข้อความต่อ 10 นาที) และ http request ที่เรียก API ของ Telegram หรือ LINE Messaging API
