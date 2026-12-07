# บทที่ 4 ติดตั้ง MQTT Node-RED InfluxDB Grafana ใน Docker

ทุกบริการอยู่ในโฟลเดอร์ `labs/pi-stack/` ของ repo นี้ ตั้งค่าไว้ให้ทำงานร่วมกันครบแล้ว
บทนี้ติดตั้งด้วยสคริปต์เดียว แล้วอธิบายว่าแต่ละไฟล์ตั้งค่าอะไรไว้ เพื่อให้แก้ต่อเองได้

## 4.1 ดาวน์โหลดและติดตั้ง

```bash
cd ~
git clone https://github.com/panlawan/esp32-mqtt-nodered-ai-course.git
cd esp32-mqtt-nodered-ai-course/labs/pi-stack
bash setup.sh
```

ครั้งแรกใช้เวลาราว 5-15 นาที เพราะต้องดาวน์โหลด image ทั้งหมดและสร้าง image ของ Node-RED
สคริปต์ทำสิ่งเหล่านี้ตามลำดับ

1. สร้างไฟล์ `.env` พร้อมรหัสสุ่มทุกตัว (รันซ้ำได้ จะไม่ทับรหัสเดิม)
2. สร้างรหัส MQTT ของบอร์ดแต่ละตัวตามรายชื่อใน `MQTT_DEVICES`
3. แปลงรหัสหน้าแก้ไข Node-RED เป็น bcrypt
4. สร้างไฟล์ผู้ใช้ของ Mosquitto
5. คัดลอก `settings.js` ของ Node-RED และสร้างแดชบอร์ด Grafana จากแม่แบบ
6. `docker compose up -d --build`
7. deploy flow ตั้งต้นเข้า Node-RED ผ่าน API (ครั้งแรกเท่านั้น)
8. พิมพ์สรุปที่อยู่และรหัสทั้งหมด

ผลลัพธ์ท้ายสุดหน้าตาแบบนี้ (รหัสของจริงจะเป็นค่าสุ่มของเครื่องตัวเอง)

```
deploy flow ตั้งต้น: HTTP 204 (204 = สำเร็จ)

Node-RED แก้ไข     http://192.168.1.50:1880        ผู้ใช้ admin     รหัส xxxxxxxxxxxxxxxx
Node-RED แผงควบคุม http://192.168.1.50:1880/ui     ผู้ใช้ operator  รหัส xxxxxxxxxxxx
Grafana            http://192.168.1.50:3000        ผู้ใช้ admin     รหัส xxxxxxxxxxxxxxxx
InfluxDB           http://192.168.1.50:8086        ผู้ใช้ admin     รหัส xxxxxxxxxxxxxxxxxxxx
MQTT               192.168.1.50 พอร์ต 1883
  บอร์ด esp32-07        MQTT_USER "esp32-07"  MQTT_PASS "xxxxxxxxxxxxxxxx"
กุญแจ API ควบคุม   X-Api-Key: xxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx
```

ดูรายการนี้อีกครั้งเมื่อไรก็ได้ด้วย `bash setup.sh show`

### ถ้าเครื่องมีโปรแกรมอื่นใช้พอร์ตอยู่แล้ว

ก่อนรัน `setup.sh` บนเครื่องที่ใช้งานอยู่แล้ว ให้ดูว่าพอร์ต 1883 1880 8086 3000 ว่างไหม

```bash
sudo ss -ltnp | grep -E ':(1883|1880|8086|3000) '
```

ถ้ามีตัวอื่นใช้อยู่ อย่าแก้ `docker-compose.yml` ตรงๆ ให้สร้างไฟล์ `docker-compose.override.yml` ข้างกัน
(ไฟล์นี้อยู่ใน `.gitignore` แล้ว `git pull` จึงไม่ทับ) ตัวอย่างจากการติดตั้งจริงบน SenseCAP M1
ซึ่งมี ChirpStack ใช้ 1883 ที่ 127.0.0.1 อยู่ก่อน จึงผูก MQTT ของชุดนี้เฉพาะไอพีวง LAN ของเครื่อง บอร์ดยังใช้พอร์ต 1883 ได้ตามปกติ

```yaml
services:
  mosquitto:
    ports: !override
      - "192.168.100.178:1883:1883"   # ไอพี Wi-Fi ของเครื่อง
      - "192.168.110.3:1883:1883"     # ไอพีสาย LAN ของเครื่อง
```

`!override` ต้องใช้ Docker Compose 2.24.4 ขึ้นไป (`docker compose version`) ถ้าต้องการย้ายไปพอร์ตอื่นแทน เช่น `"1884:1883"`
ต้องแก้ `MQTT_PORT` ในโค้ดบอร์ดให้ตรงด้วย

Node-RED 5 ถามเรื่อง Enable Update Notifications ตอนเข้าหน้าแก้ไขครั้งแรก เลือกได้ตามสะดวก ไม่มีผลกับระบบ

## 4.2 ตรวจว่าทุกบริการทำงาน

```bash
docker compose ps
```

ทุกแถวต้องเป็น `Up` (หรือ `running`) ครบสี่ตัว คือ mosquitto influxdb nodered grafana
จากนั้นเปิดเบราว์เซอร์บนคอมพิวเตอร์ในวง LAN เดียวกัน

| ที่อยู่ | ต้องเห็น |
|---|---|
| `http://<ไอพี Pi>:1880` | หน้าล็อกอิน Node-RED |
| `http://<ไอพี Pi>:1880/ui` | เบราว์เซอร์ถามชื่อผู้ใช้ (operator) แล้วเห็นแผงควบคุม |
| `http://<ไอพี Pi>:3000` | หน้าล็อกอิน Grafana |
| `http://<ไอพี Pi>:8086` | หน้าล็อกอิน InfluxDB |

![หน้าล็อกอิน Node-RED](images/nodered-login.png)

## 4.3 โครงสร้างไฟล์และสิ่งที่ตั้งค่าไว้

```
labs/pi-stack/
  docker-compose.yml           บริการทั้งหมด รุ่นที่ตรึงไว้ พอร์ต และค่าที่ส่งเข้าแต่ละบริการ
  setup.sh                     ติดตั้งและสร้างรหัส
  .env                         รหัสทั้งหมด (setup.sh สร้าง ห้ามส่งขึ้น git)
  .env.example                 ตัวอย่างรายการค่าใน .env
  mosquitto/config/
    mosquitto.conf             บังคับใช้รหัส ปิด anonymous เก็บข้อความ retain ข้ามการรีสตาร์ต
    aclfile                    สิทธิ์ราย topic
    passwd                     รหัสแบบเข้ารหัสแล้ว (setup.sh สร้าง)
  nodered/
    Dockerfile                 Node-RED 5.0.10 + node-red-dashboard 3.6.6
    settings.js                ล็อกอินหน้าแก้ไข รหัสแผงควบคุม CORS ของ /api/pump
    flow_pi.json               flow ตั้งต้น
    data/                      ข้อมูลของ Node-RED (flow ไฟล์ CSV) อยู่บน Pi
  grafana/
    provisioning/datasources/  ต่อ InfluxDB ให้อัตโนมัติ
    provisioning/dashboards/   บอก Grafana ให้โหลดแดชบอร์ดจากโฟลเดอร์
    tank.template.json         แม่แบบแดชบอร์ด (setup.sh แทนค่าลงไปเป็น dashboards/tank.json)
  sim-esp32/                   บอร์ดจำลอง
```

### Mosquitto

```
listener 1883 0.0.0.0
allow_anonymous false
password_file /mosquitto/config/passwd
acl_file /mosquitto/config/aclfile
```

สิทธิ์ใน `aclfile`

```
user nodered
topic readwrite iot/#

pattern readwrite iot/+/%u/#
```

- ผู้ใช้ `nodered` อ่านเขียนได้ทุกอุปกรณ์ เพราะเป็นผู้ดูแลระบบ
- บรรทัด `pattern` ใช้กับทุกผู้ใช้ `%u` คือชื่อผู้ใช้ที่ล็อกอิน บอร์ด `esp32-07` จึงอ่านเขียนได้เฉพาะ `iot/<site>/esp32-07/...`
  บอร์ดหนึ่งปลอมข้อมูลหรือสั่งปั๊มของบอร์ดอื่นไม่ได้ ข้อสำคัญ Mosquitto **ไม่แจ้งข้อผิดพลาด** เมื่อเขียนหรือ subscribe ผิดสิทธิ์ ข้อความแค่หายไปเงียบๆ

**เพิ่มบอร์ดตัวใหม่** แก้บรรทัด `MQTT_DEVICES` ใน `.env` เช่น `MQTT_DEVICES=esp32-07 esp32-08` แล้วรัน `bash setup.sh` ซ้ำ
สคริปต์จะสร้างรหัสของ `esp32-08` และให้ Mosquitto อ่านรายชื่อใหม่โดยไม่ตัดการเชื่อมต่อเดิม

### InfluxDB

ตั้งค่าครั้งแรกอัตโนมัติผ่านตัวแปร `DOCKER_INFLUXDB_INIT_*` ใน `docker-compose.yml`

| ค่า | ใช้ |
|---|---|
| Organization | `iot` |
| Bucket | `tank` เก็บ 90 วัน (แก้ได้ที่ `DOCKER_INFLUXDB_INIT_RETENTION` ก่อนรันครั้งแรก หรือที่หน้าเว็บ Load Data > Buckets) |
| Token | `INFLUX_TOKEN` ใน `.env` ใช้ร่วมกันทั้ง Node-RED และ Grafana |

### Node-RED

- **ล็อกอินหน้าแก้ไข** ผู้ใช้ `admin` รหัส `NR_ADMIN_PASS` (เก็บใน settings ในรูป bcrypt)
- **แผงควบคุม `/ui`** ป้องกันด้วยผู้ใช้ `operator` และ `UI_PASS` ผู้ควบคุมหน้างานจึงดูและกดสั่งได้ แต่แก้ flow ไม่ได้
- **ค่าลับไม่อยู่ใน flow** flow อ้างถึงด้วย `${MQTT_USER}` `${MQTT_PASS}` ในโหนด broker และ `env.get('INFLUX_TOKEN')` ในโหนด function
  export flow ไปแชร์ได้โดยไม่หลุดรหัส
- ชื่อเครื่อง broker ใน flow คือ `mosquitto` ไม่ใช่ไอพี เพราะคอนเทนเนอร์ใน compose เดียวกันเรียกกันด้วยชื่อบริการ

### Grafana

- ต่อ InfluxDB ให้อัตโนมัติจาก `grafana/provisioning/datasources/influxdb.yml` (ภาษาคิวรี Flux)
- แดชบอร์ด "บ่อพักน้ำ ระดับและการควบคุมปั๊ม" อยู่ในโฟลเดอร์ IoT ตั้งแต่เปิดครั้งแรก
- ติดตั้งปลั๊กอิน Business Forms (`volkovlabs-form-panel`) ให้อัตโนมัติ ใช้ทำปุ่มสั่งปั๊มในบทที่ 8

## 4.4 เข้าใช้ครั้งแรก

1. Grafana ล็อกอินด้วย `admin` และ `GRAFANA_PASSWORD` แล้วไปที่ Dashboards > IoT
2. InfluxDB ล็อกอินด้วย `admin` และ `INFLUX_PASSWORD`
3. Node-RED ล็อกอินด้วย `admin` และ `NR_ADMIN_PASS` ครั้งแรกจะถามเรื่องแจ้งเตือนรุ่นใหม่ ตอบอย่างไรก็ได้

ยังไม่มีข้อมูลจนกว่าจะมีบอร์ดส่งเข้ามา ใช้บอร์ดจำลองในหัวข้อถัดไปเพื่อทดสอบได้ทันที

## 4.5 ทดสอบ MQTT จากบรรทัดคำสั่ง

ฟังทุกข้อความของระบบ (เปิดค้างไว้ในหน้าต่างหนึ่ง)

```bash
cd ~/esp32-mqtt-nodered-ai-course/labs/pi-stack
set -a; . ./.env; set +a
docker exec -it mosquitto mosquitto_sub -u nodered -P "$MQTT_NODERED_PASS" -t 'iot/#' -v
```

ส่งค่าทดลองในฐานะบอร์ด (อีกหน้าต่างหนึ่ง)

```bash
docker exec mosquitto mosquitto_pub -u esp32-07 -P "$MQTT_PASS_esp32_07" \
  -t iot/lab1/esp32-07/telemetry -m '{"id":"esp32-07","level":65,"setpoint":60,"out":0}'
```

หน้าต่างแรกต้องเห็นข้อความนี้ และเห็น `iot/lab1/esp32-07/cmd/out 1` ตามมา เพราะ Node-RED สั่งเปิดปั๊มเมื่อระดับเกินค่าตั้ง +3

## 4.6 บอร์ดจำลอง (ทดสอบได้ก่อนมีบอร์ดจริง)

`sim-esp32/sim.js` พูดภาษาเดียวกับโค้ด `12_final_tank.cpp` ทุกอย่าง ทั้ง topic JSON คำสั่ง สถานะ online/offline และรั้วความปลอดภัย
น้ำไหลเข้าบ่อตลอดเวลา เมื่อปั๊มเปิดระดับจะลด จึงเห็นการควบคุมของ Node-RED ทำงานจริงบนกราฟ

```bash
docker compose --profile sim up -d       # เปิดบอร์ดจำลอง esp32-07
docker compose logs -f sim-esp32         # ต้องเห็น connected mosquitto as esp32-07 และ pump ON by net
docker compose stop sim-esp32            # ปิดก่อนต่อบอร์ดจริงที่ใช้ชื่อเดียวกัน
```

ห้ามเปิดบอร์ดจำลองพร้อมกับบอร์ดจริงที่ใช้ `DEVICE_ID` เดียวกัน เพราะสองเครื่องจะแย่งกันรายงานสถานะ

## 4.7 ผลการทดสอบความปลอดภัยของชุดนี้

ทดสอบเมื่อ 6 ธ.ค. 2569 ด้วยชุดไฟล์เดียวกับใน repo

| ข้อ | ทดสอบ | ผล |
|---|---|---|
| 1 | ต่อ MQTT โดยไม่ใส่รหัส | ถูกปฏิเสธ `not authorised` |
| 2 | ต่อ MQTT ด้วยรหัสผิด | ถูกปฏิเสธ `not authorised` |
| 3 | `esp32-07` เขียนไปที่ `iot/lab1/esp32-08/cmd/out` | ข้อความไม่ถึงผู้รับ ส่วน topic ของตัวเองถึงปกติ |
| 4 | เรียก `POST /api/pump` โดยไม่มีกุญแจ | `{"ok":false,"error":"bad key"}` |
| 5 | เรียก `/api/pump` พร้อมกุญแจ | `{"ok":true,"topic":"iot/lab1/esp32-07/cmd/mode","value":"ai"}` บอร์ดเปลี่ยนโหมด |
| 6 | เปิด `/ui` โดยไม่ใส่รหัส | HTTP 401 ใส่รหัสแล้ว HTTP 200 |
| 7 | อ่าน flow ผ่าน API โดยไม่ล็อกอิน | HTTP 401 |
| 8 | Node-RED ต่อ broker ด้วยรหัสจากตัวแปรสภาพแวดล้อม | `Connected to broker` ในชื่อผู้ใช้ `nodered` |
