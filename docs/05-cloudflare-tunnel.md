# บทที่ 5 เข้าใช้งานจากที่ไหนก็ได้ด้วย Cloudflare Tunnel

## 5.1 ต้องมี public IP ไหม

**ไม่ต้อง** และไม่ต้องเปิดพอร์ตที่เราเตอร์ (port forwarding) ด้วย

เน็ตบ้านส่วนใหญ่ในไทยได้ไอพีที่ใช้ร่วมกับลูกค้าคนอื่น (CGNAT) หรือได้ไอพีที่เปลี่ยนเรื่อยๆ การเปิดพอร์ตจึงมักทำไม่ได้หรือไม่เสถียร
Cloudflare Tunnel แก้ด้วยการกลับทิศ โปรแกรม `cloudflared` บน Pi **ต่อออกไปหา** Cloudflare เอง (การเชื่อมต่อขาออกอย่างเดียว)
คนที่เปิด `https://grafana.example.com` จะเข้าที่ Cloudflare แล้ว Cloudflare ส่งคำขอย้อนกลับมาตามท่อที่ Pi เปิดค้างไว้

```
มือถือ ---- HTTPS ----> Cloudflare <==== ท่อขาออกจาก Pi ==== cloudflared ---> grafana:3000 / nodered:1880
```

ข้อดีที่ได้ฟรี คือ HTTPS พร้อมใบรับรอง ไม่เปิดเผยไอพีบ้าน และวางระบบล็อกอิน Cloudflare Access ไว้หน้าแอปได้

## 5.2 สิ่งที่ส่งผ่าน Tunnel ได้และไม่ได้

| ส่งได้ | ส่งไม่ได้โดยตรง |
|---|---|
| หน้าเว็บ Grafana Node-RED InfluxDB (HTTP/HTTPS) | MQTT พอร์ต 1883 ของ ESP32 (เป็น TCP ธรรมดา ฝั่ง ESP32 ต้องมี cloudflared ด้วยจึงใช้ได้) |

**ข้อแนะนำ** ให้ ESP32 อยู่วง LAN เดียวกับ Pi แล้วใช้ Tunnel สำหรับคนที่ดูและสั่งงานจากข้างนอกเท่านั้น
ถ้าบอร์ดต้องอยู่ต่างสถานที่ ทางเลือกคือ VPN แบบ WireGuard หรือ Tailscale ระหว่างสองที่ หรือเปิด MQTT over WebSocket ผ่าน Tunnel ซึ่งต้องเปลี่ยนไลบรารีฝั่ง ESP32 (นอกขอบเขตคู่มือนี้)

## 5.3 แบบทดลอง Quick Tunnel (ไม่ต้องมีบัญชีและโดเมน)

ใช้ทดสอบว่า Tunnel ทำงานกับเครื่องของตัวเองได้ ไม่ใช่สำหรับใช้งานจริง

```bash
cd ~/esp32-mqtt-nodered-ai-course/labs/pi-stack
docker run --rm --network pi-stack_default cloudflare/cloudflared:2026.12.0 \
  tunnel --no-autoupdate --url http://grafana:3000
```

- `--network pi-stack_default` ทำให้ cloudflared อยู่วงเดียวกับบริการใน compose จึงเรียก `grafana:3000` ด้วยชื่อได้
  (ชื่อวงคือชื่อโฟลเดอร์ต่อด้วย `_default` ดูได้ด้วย `docker network ls`)
- รอจนเห็นที่อยู่แบบ `https://คำสุ่ม.trycloudflare.com` แล้วเปิดจากมือถือที่ปิด Wi-Fi (ใช้เน็ตมือถือ) ต้องเห็นหน้าล็อกอิน Grafana
- กด Ctrl+C เพื่อปิด ที่อยู่จะเปลี่ยนทุกครั้งที่เปิดใหม่ ไม่มีการรับประกันว่าจะใช้ได้ตลอด และรับคำขอพร้อมกันได้ไม่เกิน 200

ผลทดสอบจริง 7 ธ.ค. 2569 บน Pi ในบทที่ 4 (เน็ตบ้าน ไม่มี public IP ไม่ได้เปิดพอร์ตที่เราเตอร์)

```
INF Registered tunnel connection connIndex=0 ... location=bkk08 protocol=quic
URL=https://like-friday-kent-robbie.trycloudflare.com      (ที่อยู่สุ่ม ปิดไปแล้ว)
curl https://...trycloudflare.com/api/health   ->  HTTP 200  ผ่านเครื่องของ Cloudflare 104.16.x.x
```

ล็อกอิน Grafana ผ่านที่อยู่นั้นแล้วเห็นแดชบอร์ดพร้อมข้อมูลสดจากบอร์ด ESP32 จริง

![Grafana ที่เปิดผ่าน Quick Tunnel ข้อมูลจริงจากบอร์ด](images/tunnel-grafana-dashboard.png)

ปุ่มสั่งปั๊มบนแดชบอร์ดยังเรียก Node-RED ที่ `NODERED_PUBLIC_URL` (ที่อยู่ในบ้านแบบ http) เบราว์เซอร์ที่เปิด Grafana ผ่าน https จะไม่ยอมเรียก
ถ้าต้องการกดปุ่มจากข้างนอก ให้ทำแบบถาวรในหัวข้อ 5.4 แล้วตั้ง `NODERED_PUBLIC_URL` เป็นที่อยู่ Tunnel ของ Node-RED

## 5.4 แบบถาวรด้วยโดเมนของตัวเอง

### สิ่งที่ต้องมี

- บัญชี Cloudflare (แผนฟรีใช้ได้)
- โดเมนที่เพิ่มเข้า Cloudflare แล้ว วิธีง่ายสุดคือเปลี่ยน nameserver ของโดเมนไปที่ Cloudflare ตามที่หน้าเว็บบอก

### ขั้นที่ 1 วางระบบล็อกอินก่อนเปิดเส้นทาง

ทำขั้นนี้ก่อน มิฉะนั้นช่วงที่เปิดเส้นทางแล้วยังไม่ได้ตั้ง Access ใครก็เข้าได้

1. เข้า Cloudflare dashboard ไปที่ **Zero Trust** > **Access controls** > **Applications**
2. เลือก **Create new application** > **Self-hosted and private** > **Add public hostname**
3. ใส่ชื่อย่อยและโดเมน เช่น `nodered` . `example.com`
4. ส่วน Access policies สร้างนโยบาย Allow ระบุอีเมลของผู้ที่อนุญาต และเลือกวิธียืนยันตัวตนแบบรหัสครั้งเดียวทางอีเมล (One-time PIN)
5. กด **Create** ทำซ้ำสำหรับ `grafana.example.com`

Access ปฏิเสธทุกคนเป็นค่าเริ่มต้น ผู้ใช้ต้องตรงกับนโยบาย Allow เท่านั้นจึงเข้าได้

### ขั้นที่ 2 สร้าง Tunnel และนำ token มาใส่ใน .env

1. ไปที่ **Networking** > **Tunnels** เลือก **Create a tunnel** เลือกชนิด Cloudflared
2. ตั้งชื่อ เช่น `iot-pi` แล้วกด Create Tunnel
3. หน้าถัดไปแสดงคำสั่งติดตั้งตามระบบปฏิบัติการ ให้เลือก Docker แล้วคัดลอก **ข้อความยาวหลัง `--token`** (ไม่ต้องรันคำสั่งของหน้าเว็บ เพราะชุดนี้มีบริการ cloudflared อยู่แล้ว)
4. บน Pi เปิด `.env` ใส่ค่าในบรรทัด `TUNNEL_TOKEN=` แล้วเปิดบริการ

```bash
nano .env                                  # ใส่ TUNNEL_TOKEN=eyJh...
docker compose --profile tunnel up -d
docker compose logs cloudflared | tail     # ต้องเห็น Registered tunnel connection
```

5. กลับไปหน้าเว็บ สถานะของ tunnel ต้องเป็น **Healthy**

### ขั้นที่ 3 เพิ่มเส้นทางไปยังแต่ละบริการ

ในหน้า tunnel ที่สร้าง แท็บ **Routes** > **Add route** > **Published application**

| Subdomain | Domain | Service URL |
|---|---|---|
| `grafana` | `example.com` | `http://grafana:3000` |
| `nodered` | `example.com` | `http://nodered:1880` |

ใช้ชื่อบริการใน compose (`grafana` `nodered`) ไม่ใช่ `localhost` เพราะ cloudflared รันอยู่ในคอนเทนเนอร์ของตัวเอง
ไม่แนะนำให้เปิด InfluxDB ออกข้างนอก ผู้ดูแลเข้าจากในบ้านพอ

### ขั้นที่ 4 ทดสอบ

เปิด `https://grafana.example.com` จากมือถือที่ใช้เน็ตมือถือ ต้องเจอหน้าขออีเมลของ Cloudflare ก่อน ใส่อีเมลที่อนุญาต รับรหัสทางอีเมล แล้วจึงเห็นหน้าล็อกอิน Grafana

## 5.5 ให้ปุ่มบน Grafana สั่งงานได้เมื่อเปิดจากข้างนอก

ปุ่มสั่งปั๊มบน Grafana ทำงานในเบราว์เซอร์ของผู้กด แล้วเรียก `POST /api/pump` ของ Node-RED ตรงๆ (บทที่ 8)
เมื่อเปิดจากข้างนอก ที่อยู่นี้ต้องเป็นที่อยู่สาธารณะของ Node-RED

1. แก้ `.env` บรรทัด `NODERED_PUBLIC_URL=https://nodered.example.com` แล้วรัน `bash setup.sh` ให้สร้างแดชบอร์ดใหม่
2. ที่ Cloudflare Access สร้างแอปพลิเคชันเพิ่มอีกหนึ่งตัวสำหรับเส้นทาง `nodered.example.com/api/pump` แล้วใช้นโยบายแบบ **Bypass**
   เหตุผล เบราว์เซอร์ที่เรียกข้ามโดเมนจาก Grafana ไม่ได้ส่งคุกกี้ล็อกอินของ Access ไปด้วย ถ้าไม่ bypass คำขอจะถูกเปลี่ยนเส้นทางไปหน้าล็อกอินแล้วล้ม
   เส้นทางนี้ยังปลอดภัยเพราะ Node-RED ตรวจกุญแจ `X-Api-Key` ทุกครั้ง

หมายเหตุ ขั้นตอนในบทนี้เขียนตามเอกสารทางการของ Cloudflare (ตรวจเมื่อ ธ.ค. 2569) ชื่อเมนูบนหน้าเว็บเปลี่ยนได้ตามรุ่น ถ้าหาไม่เจอให้ค้นคำว่า Tunnels หรือ Applications ในช่องค้นหาของ dashboard

## 5.6 ข้อควรระวัง

- ห้ามเปิดหน้าแก้ไข Node-RED ออกอินเทอร์เน็ตโดยไม่มี Access ข้างหน้า ผู้ที่เข้าหน้าแก้ไขได้สั่งรันโค้ดบน Pi ได้
- token ของ tunnel คือกุญแจของท่อ ใครได้ไปจะเปิดท่อแทนเครื่องเราได้ ถ้าหลุดให้ลบ tunnel แล้วสร้างใหม่
- ตรวจรายชื่อผู้เข้าใช้ได้ที่ Zero Trust > Logs > Access
