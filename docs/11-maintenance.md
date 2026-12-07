# บทที่ 11 สำรองข้อมูล อัปเดต และดูแลระบบ

## 11.1 สิ่งที่ต้องสำรอง

| อะไร | อยู่ที่ไหน | วิธี |
|---|---|---|
| รหัสทั้งหมด | `labs/pi-stack/.env` | คัดลอกเก็บในที่ปลอดภัย (ตัวจัดการรหัสผ่าน) ไม่ใช่ใน git |
| flow ของ Node-RED และไฟล์ CSV | `labs/pi-stack/nodered/data/` | คัดลอกทั้งโฟลเดอร์ |
| ฐานข้อมูล InfluxDB | volume `influxdb-data` | `influx backup` ตามด้านล่าง |
| แดชบอร์ดที่แก้ในหน้าเว็บ | volume `grafana-data` | Export as JSON หรือสำรอง volume |

สำรอง InfluxDB เป็นไฟล์

```bash
cd ~/esp32-mqtt-nodered-ai-course/labs/pi-stack
set -a; . ./.env; set +a
docker exec influxdb influx backup /tmp/bk -t "$INFLUX_TOKEN"
docker cp influxdb:/tmp/bk ./backup-influx-$(date +%Y%m%d)
docker exec influxdb rm -rf /tmp/bk
```

ผลจริงบนเครื่องทดสอบ (ข้อมูลราวหนึ่งวัน 15,969 จุดของค่า level)

```
INFO: Downloading metadata snapshot
INFO: Backing up TSM for shard 1
328K    backup-influx-20261207
```

### ตรวจว่าไฟล์สำรองใช้ได้จริง โดยไม่ทับข้อมูลเดิม

ไฟล์สำรองที่ไม่เคยลองคืนค่า ไม่ควรนับว่ามีไฟล์สำรอง ให้ลองคืนค่าลง bucket ชื่อใหม่ แล้วนับแถวเทียบกับของเดิม

```bash
docker cp ./backup-influx-20261207 influxdb:/tmp/bk
docker exec influxdb influx restore /tmp/bk --bucket "$INFLUX_BUCKET" --new-bucket tank_restore -t "$INFLUX_TOKEN"

for b in "$INFLUX_BUCKET" tank_restore; do
  docker exec influxdb influx query -t "$INFLUX_TOKEN" -o "$INFLUX_ORG" \
    "from(bucket:\"$b\") |> range(start:-24h) |> filter(fn:(r)=>r._field==\"level\") |> group() |> count()"
done

docker exec influxdb influx bucket delete -n tank_restore -o "$INFLUX_ORG" -t "$INFLUX_TOKEN"   # ลบ bucket ทดสอบ
docker exec influxdb rm -rf /tmp/bk
```

ผลจริง ทั้งสอง bucket ได้ `15969` เท่ากัน

คืนค่าจริงเมื่อฐานข้อมูลเสีย `docker cp` โฟลเดอร์กลับเข้าคอนเทนเนอร์แล้วใช้ `influx restore /tmp/bk -t "$INFLUX_TOKEN" --full`
`--full` เขียนทับทุกอย่างรวมทั้งผู้ใช้และ token ใช้เฉพาะกับเครื่องที่ข้อมูลเสียแล้วเท่านั้น

ตั้งสำรองอัตโนมัติทุกคืน ใส่ในตารางเวลาด้วย `crontab -e`

```
30 2 * * * cd /home/pi/esp32-mqtt-nodered-ai-course/labs/pi-stack && tar czf /home/pi/backup-nodered-$(date +\%a).tgz nodered/data .env
```

ได้ไฟล์หมุนเวียน 7 ไฟล์ตามวันในสัปดาห์ ควรคัดลอกออกนอกเครื่องเป็นระยะ เพราะถ้าการ์ด SD เสียไฟล์สำรองในการ์ดก็หายด้วย

ทดลองคำสั่ง tar นี้บนเครื่องทดสอบ ได้ไฟล์ขนาดราว 150 KB มี `flows.json` ไฟล์ CSV และ `.env`
ไฟล์นี้มีรหัสทุกตัวของระบบ (`.env`) จึงต้องเก็บในที่ที่คนอื่นเข้าไม่ได้ ห้ามอัปโหลดไปที่สาธารณะ

คัดลอกออกนอกเครื่องจากคอมพิวเตอร์ของตัวเอง

```bash
scp pi@iot-pi.local:backup-nodered-*.tgz ~/backup-iot-pi/
```

## 11.2 อัปเดต

รุ่นของทุกบริการตรึงไว้ใน `docker-compose.yml` เพื่อให้ผลเหมือนที่ทดสอบไว้ การอัปเดตจึงเป็นการตัดสินใจ ไม่ใช่เกิดเอง

1. สำรองตามหัวข้อ 11.1
2. แก้เลขรุ่นใน `docker-compose.yml` ทีละบริการ (ดูบันทึกการเปลี่ยนแปลงของบริการนั้นก่อน)
3. `docker compose pull && docker compose up -d --build`
4. ทดสอบตามบทที่ 10 อย่างน้อยข้อ T1 P2 P3

อัปเดตระบบปฏิบัติการของ Pi เดือนละครั้ง `sudo apt update && sudo apt full-upgrade -y && sudo reboot`

## 11.3 ตรวจสุขภาพ

| ดู | คำสั่ง | สัญญาณผิดปกติ |
|---|---|---|
| บริการ | `docker compose ps` | สถานะ Restarting วนซ้ำ |
| พื้นที่ | `df -h /` | ใช้เกินร้อยละ 85 |
| หน่วยความจำ | `docker stats --no-stream` | ตัวใดตัวหนึ่งใช้แรมเกือบเต็ม |
| อุณหภูมิ | `vcgencmd measure_temp` | เกิน 80 องศา ควรติดฮีตซิงก์หรือพัดลม |
| ไฟเลี้ยง | `vcgencmd get_throttled` | ไม่ใช่ `0x0` |

ข้อมูลใน InfluxDB ลบตัวเองเมื่อเก่ากว่า 90 วัน ไฟล์ CSV ไม่ลบเอง ลบไฟล์เก่าด้วย
`find nodered/data/csv -name '*.csv' -mtime +180 -delete`

## 11.4 เปลี่ยนรหัส

| รหัส | วิธีเปลี่ยน |
|---|---|
| MQTT ของบอร์ด | ลบบรรทัด `MQTT_PASS_esp32_07` ใน `.env` แล้วรัน `bash setup.sh` จะได้รหัสใหม่ จากนั้นอัปโหลดโค้ดบอร์ดใหม่ |
| หน้าแก้ไข Node-RED | แก้ `NR_ADMIN_PASS` เป็นรหัสใหม่ ลบบรรทัด `NR_ADMIN_HASH` แล้วรัน `bash setup.sh` |
| แผงควบคุม `/ui` | แก้ `UI_PASS` แล้ว `docker compose up -d nodered` |
| กุญแจ API | แก้ `CONTROL_KEY` แล้ว `bash setup.sh` (สร้างแดชบอร์ด Grafana ใหม่ด้วยกุญแจใหม่) |
| Grafana | เปลี่ยนในหน้าเว็บ Profile > Change password (ค่าใน `.env` ใช้แค่ตอนเปิดครั้งแรก) |
| InfluxDB | เปลี่ยนในหน้าเว็บ ค่าใน `.env` ใช้แค่ตอนเปิดครั้งแรก |

## 11.5 เริ่มใหม่ทั้งหมด

```bash
docker compose --profile sim --profile tunnel --profile tailscale --profile ai down -v   # ลบข้อมูลทุกอย่าง
rm -f .env mosquitto/config/passwd
rm -rf nodered/data
bash setup.sh
```
