# Lab 3.4 - เก็บข้อมูลย้อนหลังด้วย InfluxDB และ Grafana (30 นาที)

> ในหลักสูตรนี้ทำเป็นสาธิต + ให้ผู้เรียนที่เร็วทำตาม ไม่ใช่เช็กพอยต์บังคับ
> เหตุผล: dashboard ของ Node-RED เก็บข้อมูลไว้ในหน่วยความจำเท่านั้น รีสตาร์ตแล้วกราฟหาย
>         งานจริงจึงต้องมีฐานข้อมูลอนุกรมเวลาแยกออกมา

## ทางเลือกที่ 1 - ไฟล์ CSV (ง่ายที่สุด ใช้ได้ทันที)
ต่อ output ที่ 4 ของ function "แยกค่าออกเป็นสาย" เข้า function ใหม่

```javascript
const p = msg.payload;
const ts = new Date().toISOString();
msg.payload = `${ts},${p.id},${p.level},${p.setpoint},${p.volt},${p.out}\n`;
return msg;
```

แล้วต่อเข้า node `file`
- Filename `/data/telemetry.csv` (โฟลเดอร์ `/data` ของ container Node-RED ซึ่งเก็บถาวรบนเซิร์ฟเวอร์)
- Action `append to file`
- ปิด `Add newline to each payload` เพราะเราใส่ `\n` เองแล้ว

ตรวจผล: ผู้เรียนไม่มีสิทธิ์เข้าเครื่องเซิร์ฟเวอร์ ให้อ่านไฟล์กลับด้วย node `file in` (Filename เดียวกัน Output เป็น a single utf8 string) ต่อเข้า `debug`
หรือวิทยากรตรวจให้บนเซิร์ฟเวอร์ด้วย `docker exec <container> tail -f /data/telemetry.csv`

ข้อจำกัด: ไฟล์โตไม่จำกัด ค้นหาช้า และไม่มีการสรุปค่าตามช่วงเวลา เหมาะกับงานเก็บสั้นๆ เท่านั้น

## ทางเลือกที่ 2 - InfluxDB + Grafana (แนวทางใช้งานจริง)

### การติดตั้ง
ส่วนนี้วิทยากรสาธิตบนเซิร์ฟเวอร์ของการอบรมเท่านั้น ผู้เรียนไม่ต้องติดตั้ง
ถ้าชุดเซิร์ฟเวอร์ของการอบรมยังไม่มี InfluxDB และ Grafana ให้สาธิตด้วยภาพหน้าจอแทน

```bash
# ตัวอย่างการเพิ่มด้วย docker บนเครื่องใดก็ได้
docker run -d --name influxdb -p 8086:8086 influxdb:2
docker run -d --name grafana  -p 3000:3000 grafana/grafana
# ตั้งค่าครั้งแรกที่ http://<เครื่อง>:8086  org = training  bucket = iot  แล้วคัดลอก API token
```

### ต่อ Node-RED เข้า InfluxDB
1. Manage palette -> Install -> `node-red-contrib-influxdb`
2. ลาก node `influxdb out` ต่อจาก function ที่ให้ object ของ telemetry
3. ตั้งค่า server: URL `http://influxdb:8086` (ชื่อ container ในวงเดียวกับ Node-RED) · Version `2.0` · ใส่ Token, Organisation `training`, Bucket `iot`
4. Measurement ตั้งเป็น `telemetry`
5. ใส่ function ข้างหน้าเพื่อแยก field กับ tag

```javascript
// InfluxDB แยกสองอย่าง
//   tag   = ป้ายกำกับที่ใช้กรอง ค่าไม่เยอะ เช่น รหัสอุปกรณ์
//   field = ค่าที่วัดได้จริง เปลี่ยนตลอดเวลา
const p = msg.payload;
msg.payload = [
  { level: p.level, setpoint: p.setpoint, volt: p.volt, rssi: p.rssi },   // fields
  { device: p.id, site: 'lab1' }                // tags
];
return msg;
```

### สร้างแดชบอร์ดใน Grafana
1. Connections -> Add new data source -> InfluxDB
   - Query language `Flux` · URL `http://influxdb:8086` · ใส่ Organization, Token, Default bucket
2. New dashboard -> Add visualization -> เลือก data source แล้ววาง query

```
from(bucket: "iot")
  |> range(start: -6h)
  |> filter(fn: (r) => r._measurement == "telemetry")
  |> filter(fn: (r) => r._field == "level")
  |> aggregateWindow(every: 1m, fn: mean)
```

3. ตั้ง Panel เป็น Time series แล้ว Save

## เปรียบเทียบให้ผู้เรียนเห็นภาพ
| | Node-RED chart | ไฟล์ CSV | InfluxDB + Grafana |
|---|---|---|---|
| เก็บถาวร | ไม่ | ได้ | ได้ |
| ย้อนหลังได้นาน | นาที-ชั่วโมง | จำกัดที่ขนาดไฟล์ | เดือน-ปี |
| สรุปค่าเฉลี่ย/สูงสุด | ไม่ | ต้องเขียนเอง | มีในตัว |
| ความยากในการติดตั้ง | ไม่มี | ไม่มี | ปานกลาง |
| เหมาะกับ | ดูสดหน้างาน | เก็บสั้นๆ ส่งต่อ Excel | ระบบใช้งานจริง |

## ข้อควรระวังเมื่อนำไปใช้จริง
- ถ้าติดตั้งบนบอร์ดเล็กอย่าง Raspberry Pi อย่าให้ InfluxDB เขียนลง SD การ์ดถี่เกินไป SD จะพังเร็ว ควรใช้ SSD
- ตั้ง retention policy ของ bucket ให้ลบข้อมูลเก่าอัตโนมัติ ไม่งั้นดิสก์เต็ม
