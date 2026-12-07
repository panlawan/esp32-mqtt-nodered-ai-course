# บทที่ 12 ปัญหาที่เจอบ่อยและวิธีแก้

## 12.1 Raspberry Pi และ Docker

| อาการ | สาเหตุที่พบบ่อย | วิธีแก้ |
|---|---|---|
| `ssh: Could not resolve hostname iot-pi.local` | เครื่องไม่รู้จักชื่อ .local หรือ Pi ยังบูตไม่เสร็จ | ใช้ไอพีจากหน้าเราเตอร์แทน รอ 2-3 นาทีหลังเสียบไฟครั้งแรก |
| `permission denied ... docker.sock` | ยังไม่ได้ออกแล้วเข้าใหม่หลัง `usermod` | `exit` แล้ว SSH ใหม่ |
| `no matching manifest for linux/arm/v7` | ลง Raspberry Pi OS 32 บิต | ลงใหม่เป็น 64 บิต `uname -m` ต้องได้ `aarch64` |
| `port is already allocated` | มีโปรแกรมอื่นใช้พอร์ตเดียวกัน | `sudo ss -ltnp` หาตัวที่ใช้ แล้วปิด หรือแก้พอร์ตฝั่งซ้ายใน `docker-compose.yml` |
| บริการรีสตาร์ตวน หรือเครื่องค้างแบบสุ่ม | ไฟเลี้ยงไม่พอ หรือการ์ด SD เสื่อม | `vcgencmd get_throttled` เปลี่ยนอะแดปเตอร์ ย้ายไปใช้ SSD |
| `setup.sh` จบเงียบไม่พิมพ์สรุป | คำสั่งในสคริปต์ล้ม | รันใหม่ด้วย `bash -x setup.sh` ดูบรรทัดสุดท้ายก่อนหยุด |
| `docker stats` แสดงแรม `0B / 0B` | เคอร์เนลของ Pi ปิด memory cgroup | ระบบทำงานได้ปกติ ถ้าต้องการดูแรมทำตามบทที่ 2 หัวข้อ 2.7 |
| `WARNING: REMOTE HOST IDENTIFICATION HAS CHANGED!` | เขียนการ์ดใหม่ให้ Pi ตัวเดิม | `ssh-keygen -R iot-pi.local` แล้ว ssh ใหม่ |
| `hostname -I` แสดงหลายไอพี ไม่รู้จะใช้ตัวไหน | Docker และ VPN สร้างการ์ดเสมือน | ใช้ไอพีของ `eth0` หรือ `wlan0` ที่อยู่วงเดียวกับเราเตอร์ `ip -4 addr show wlan0` |

## 12.2 MQTT

| อาการ | สาเหตุ | วิธีแก้ |
|---|---|---|
| บอร์ดพิมพ์ `rc=5` | รหัสหรือชื่อผู้ใช้ผิด | ดูรหัสด้วย `bash setup.sh show` ชื่อผู้ใช้ต้องตรงกับ `DEVICE_ID` |
| บอร์ดพิมพ์ `rc=-2` | ต่อเครื่องไม่ได้ ไอพีผิด หรือคนละวง | ping ไอพีของ Pi จากคอมพิวเตอร์ที่อยู่ Wi-Fi เดียวกับบอร์ด |
| ต่อได้แต่ข้อความไม่ไป | ส่งไป topic ที่ไม่ใช่ของตัวเอง ACL ทิ้งเงียบ | ตรวจว่า topic เป็น `iot/<site>/<ชื่อผู้ใช้>/...` |
| บอร์ดหลุดแล้วต่อใหม่ซ้ำทุกไม่กี่วินาที | สองเครื่องใช้ client id เดียวกัน | ปิดบอร์ดจำลองเมื่อใช้บอร์ดจริงชื่อเดียวกัน |
| เพิ่มบอร์ดใหม่แล้วถูกปฏิเสธ | ยังไม่ได้รัน `setup.sh` หลังแก้ `MQTT_DEVICES` | รัน `bash setup.sh` ซ้ำ |

## 12.3 Node-RED InfluxDB Grafana

| อาการ | สาเหตุ | วิธีแก้ |
|---|---|---|
| โหนด mqtt ขึ้น `disconnected` | รหัส `nodered` ไม่ตรงกับ passwd | รัน `bash setup.sh` ให้สร้าง passwd ใหม่ แล้ว `docker compose restart nodered` |
| debug ขึ้น 401 จาก InfluxDB | token ผิด | ตรวจ `INFLUX_TOKEN` ใน `.env` ตรงกับ token ใน InfluxDB (Load Data > API Tokens) |
| debug ขึ้น 404 bucket not found | ชื่อ bucket ไม่ตรง | ตรวจ `INFLUX_BUCKET` |
| กราฟ Grafana ว่าง | เลือกช่วงเวลาที่ยังไม่มีข้อมูล หรือตัวเลือกอุปกรณ์ว่าง | เลือก Last 15 minutes และเลือกอุปกรณ์ด้านบน |
| กดปุ่มบน Grafana ขึ้น ติดต่อ Node-RED ไม่ได้ | `NODERED_PUBLIC_URL` เข้าไม่ถึงจากเบราว์เซอร์ หรือเปิด Grafana ผ่าน HTTPS แต่ Node-RED เป็น HTTP | ใช้ที่อยู่แบบเดียวกันทั้งคู่ (ในบ้านใช้ http ทั้งคู่ ข้างนอกใช้ https ของ Tailscale หรือ Tunnel ทั้งคู่) แล้วรัน `bash setup.sh` |
| เปิด `https://iot-pi....ts.net` ไม่ขึ้น | เครื่องที่เปิดดูไม่ได้อยู่ใน tailnet หรือยังไม่ได้เปิด HTTPS ของ tailnet | เปิดแอป Tailscale ล็อกอินบัญชีเดียวกัน และทำขั้นที่ 3 ของหัวข้อ 5.3 แล้ว `docker restart tailscale` |
| log ของ tailscale ขึ้น `not able to issue TLS certs` | ยังไม่ได้กด Enable HTTPS ที่หน้า DNS | ทำขั้นที่ 3 ของหัวข้อ 5.3 |
| เปิด Funnel แล้วคนนอกเข้าไม่ได้ | ยังไม่ได้เพิ่มสิทธิ์ funnel ใน policy หรือ DNS สาธารณะยังไม่อัปเดต | ทำข้อ 1 ของหัวข้อ 5.4 แล้วรอ 1-3 นาที |
| กดปุ่มแล้วขึ้น `bad key` | กุญแจในแดชบอร์ดเก่ากว่าใน `.env` | รัน `bash setup.sh` แล้ว `docker compose restart grafana` |
| `/ui` ไม่ถามรหัส | `settings.js` ใน `nodered/data` เป็นของเก่า | ลบ `nodered/data/settings.js` แล้วรัน `bash setup.sh` |

## 12.4 ESP32

| อาการ | สาเหตุ | วิธีแก้ |
|---|---|---|
| มองไม่เห็นพอร์ต | สาย USB ชาร์จอย่างเดียว หรือไม่มีไดรเวอร์ CP210x | เปลี่ยนสาย ติดตั้งไดรเวอร์ |
| อัปโหลดค้างที่ `Connecting....` | บอร์ดไม่เข้าโหมดโปรแกรม | กดปุ่ม BOOT ค้างไว้ระหว่างที่ขึ้น Connecting |
| ต่อ Wi-Fi ไม่ติด | Wi-Fi เป็น 5 GHz หรือรหัสผิด | ใช้ 2.4 GHz ตรวจตัวพิมพ์เล็กใหญ่ |
| ค่า P1 เป็น 0 หรือ 4095 ตลอด | จัมเปอร์ JGPIO36 ไม่ได้อยู่ฝั่ง P | ตรวจตาม `labs/PINMAP.md` |
| จอ LCD สว่างแต่ไม่มีตัวอักษร | ความเข้มจอ หรือที่อยู่ I2C ไม่ใช่ 0x27 | หมุนตัวต้านทานปรับค่าหลังจอ ใช้ lab1_5 สแกนที่อยู่ |
| AI ตอบ `http begin failed` หรือ timeout | `AI_URL` ผิด หรือ Ollama ไม่ได้ฟัง 0.0.0.0 | ทดสอบด้วย curl ในบทที่ 9 จากเครื่องอื่นก่อน |
| AI ตอบ `conn fail -1` ภายในไม่กี่สิบมิลลิวินาที | Ollama ไม่ได้เปิด หรือไอพี พอร์ต firewall ปิดกั้น | `curl http://<ไอพี>:<พอร์ต>/api/version` จาก Pi ต้องได้รุ่น ถ้าได้จากเครื่องตัวเองแต่ไม่ได้จาก Pi แปลว่ายังฟังแค่ในเครื่อง |
| หน้าต่างอนุกรมพิมพ์ `รับคำสั่ง out` ซ้ำหลายครั้งต่อวินาที | บอร์ดกับ flow ส่งหากันวน (โค้ดรุ่นก่อน 7 ธ.ค. 2569) | อัปเดตโค้ดบอร์ดและ `flow_pi.json` จาก repo ดูบทที่ 8 |
| `ไม่เปลี่ยนปั๊ม (สลับถี่เกิน 10 วินาที หรือรั้วกันไว้)` | กดสั่งถี่เกินไป หรือระดับน้ำผิดเงื่อนไขรั้ว | ปกติ รอ 10 วินาทีแล้วสั่งใหม่ |
| อยู่โหมด ai แล้วปั๊มเปิดปิดเองทุก 10 วินาที โดย `ai-fallback` | AI ไม่ตอบเกิน 90 วินาที | ปกติ บอร์ดคุมเองแทน แก้ที่เครื่อง Ollama แล้วบอร์ดจะกลับไปใช้คำตัดสินของ AI เอง |
| AI ตอบผิดบ่อย | โมเดลเล็ก | ปกติ รั้วในบอร์ดยังกันความเสียหาย ดูบทที่ 9 หัวข้อ 9.6 |

## 12.5 ดู log

```bash
docker compose logs --tail 50 mosquitto
docker compose logs --tail 50 nodered
docker compose logs --tail 50 grafana
docker compose logs --tail 50 cloudflared
docker compose logs --tail 50 tailscale
```

ฝั่งบอร์ดดูจากหน้าต่างอนุกรม `pio device monitor -b 115200`
