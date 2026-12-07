# บทที่ 5 เข้าใช้งานจากที่ไหนก็ได้ (Tailscale และ Cloudflare Tunnel)

## 5.1 ต้องมี public IP ไหม

**ไม่ต้อง** และไม่ต้องเปิดพอร์ตที่เราเตอร์ (port forwarding) ด้วย ทั้งสองวิธีในบทนี้ทดสอบจริงบนเน็ตบ้านที่ไม่มี public IP แล้ว

เน็ตบ้านส่วนใหญ่ในไทยได้ไอพีที่ใช้ร่วมกับลูกค้าคนอื่น (CGNAT) หรือได้ไอพีที่เปลี่ยนเรื่อยๆ การเปิดพอร์ตจึงมักทำไม่ได้หรือไม่เสถียร
ทั้ง Tailscale และ Cloudflare Tunnel แก้ด้วยการกลับทิศ โปรแกรมบน Pi **ต่อออกไปหา** ผู้ให้บริการเอง (การเชื่อมต่อขาออกอย่างเดียว)
แล้วคำขอจากข้างนอกจะวิ่งย้อนกลับมาตามท่อที่ Pi เปิดค้างไว้

## 5.2 เลือกวิธีไหนดี

| ระดับ | วิธี | ต้องมีโดเมน | ค่าใช้จ่าย | ใครเข้าได้ | เหมาะกับ |
|---|---|---|---|---|---|
| 1 | วง LAN เดียวกัน (บทที่ 4) | ไม่ | ฟรี | คนในวงเดียวกัน | ห้องอบรม ห้องทดลอง |
| 2 | **Tailscale** (หัวข้อ 5.3) **แนะนำ** | ไม่ | ฟรี (ไม่เกิน 3 ผู้ใช้ 100 เครื่อง) | เฉพาะเครื่องที่ล็อกอินเข้า tailnet ของเรา | ใช้เองหรือในทีม ดูและสั่งงานจากมือถือ |
| 3a | Tailscale Funnel (หัวข้อ 5.4) | ไม่ | ฟรี | ทุกคนบนอินเทอร์เน็ต | เปิดให้คนนอกดูชั่วคราว เช่นสาธิต |
| 3b | Cloudflare Tunnel + Access (หัวข้อ 5.6) | ต้องมี (ประมาณ 300-500 บาทต่อปี) | ฟรี นอกจากค่าโดเมน | ทุกคน แต่ต้องผ่านหน้าล็อกอินของ Cloudflare | ระบบใช้งานจริงที่ลูกค้าหรือหลายคนเปิดดู |

**ทำไมแนะนำ Tailscale เป็นหลัก** ไม่ต้องซื้อโดเมน ตั้งเสร็จในไม่กี่นาที ได้ HTTPS จริง
และหน้าเว็บไม่ได้เปิดสู่อินเทอร์เน็ตเลย คนแปลกหน้าจึงมองไม่เห็นหน้าล็อกอินให้ลองเดารหัส
ข้อแลกคือเครื่องที่จะเปิดดูต้องลงแอป Tailscale (มีทุกระบบ Android iOS Windows macOS Linux)

**ข้อจำกัดร่วม** ทั้งสองวิธีส่งหน้าเว็บ Grafana และ Node-RED ได้ดี แต่ให้ ESP32 อยู่วง LAN เดียวกับ Pi แล้วส่ง MQTT ตรง
ถ้าบอร์ดต้องอยู่ต่างสถานที่ ให้ Pi กับเราเตอร์ฝั่งบอร์ดอยู่ tailnet เดียวกันแบบ subnet router (นอกขอบเขตคู่มือนี้)

## 5.3 ระดับ 2 Tailscale (แนะนำ ไม่ต้องมีโดเมน)

```
มือถือ (แอป Tailscale) ==== ท่อเข้ารหัส WireGuard ====> คอนเทนเนอร์ tailscale บน Pi ---> grafana:3000 / nodered:1880
                       https://iot-pi.<ชื่อ tailnet>.ts.net
```

ชุด pi-stack มีบริการ `tailscale` อยู่ใน `docker-compose.yml` แล้ว (profile `tailscale`) และไฟล์ `tailscale/serve.json` กำหนดว่า

| ที่อยู่ | ไปที่ |
|---|---|
| `https://iot-pi.<ชื่อ tailnet>.ts.net` | Grafana |
| `https://iot-pi.<ชื่อ tailnet>.ts.net:8443` | Node-RED (หน้าแก้ไข `/` แผงควบคุม `/ui` และ API `/api/pump`) |

ทำไมรันใน Docker แทนการลง Tailscale บนตัว Pi ไม่ต้องติดตั้งอะไรเพิ่ม ไม่ชนกับ Tailscale ที่เครื่องอาจมีอยู่แล้ว
(Pi ที่ใช้ทดสอบคู่มือนี้มี Tailscale ของอีกบัญชีหนึ่งลงอยู่แล้ว ทั้งสองตัวทำงานคู่กันได้) และลบทิ้งได้ในคำสั่งเดียว

### ขั้นที่ 1 สมัครบัญชี

1. เข้า `https://login.tailscale.com` ล็อกอินด้วยบัญชี Google Microsoft GitHub หรือ Apple บัญชีแรกที่ล็อกอินจะได้ tailnet ใหม่ของตัวเอง
2. ครั้งแรกจะมีแบบสอบถามสั้นๆ สามข้อ ตอบอะไรก็ได้ ข้อสุดท้ายกด Finish ได้เลย
3. ถ้าล็อกอินด้วยอีเมลขององค์กร (เช่นอีเมลมหาวิทยาลัย) หน้า admin อาจขึ้นแถบ Trial 14 days left
   เป็นช่วงทดลองฟีเจอร์ของแผนเสียเงิน เมื่อหมดช่วงทดลองโดยไม่เพิ่มบัตร ทุกอย่างในบทนี้ยังใช้ได้ด้วยแผนฟรี
   (ตรวจเงื่อนไขล่าสุดได้ที่หน้า Pricing ของ Tailscale) นักศึกษาที่ทำตามเองแนะนำให้ใช้บัญชี Gmail หรือ GitHub ส่วนตัว

### ขั้นที่ 2 เปิดคอนเทนเนอร์และนำ Pi เข้า tailnet

มีสองทาง เลือกทางใดทางหนึ่ง

**ทาง ก ใช้ลิงก์ล็อกอิน (ง่ายที่สุด เหมาะกับเครื่องเดียว)** ปล่อย `TS_AUTHKEY=` ใน `.env` ว่างไว้

```bash
cd ~/esp32-mqtt-nodered-ai-course/labs/pi-stack
docker compose --profile tailscale up -d tailscale
docker logs tailscale 2>&1 | grep -A2 "To authenticate"
```

จะเห็นลิงก์แบบ `https://login.tailscale.com/a/xxxxxxxx` เปิดลิงก์นั้นในเบราว์เซอร์ที่ล็อกอินไว้ แล้วกด **Connect**
ลิงก์มีอายุสั้น ถ้าหมดอายุให้รันคำสั่ง `docker logs` อีกครั้งเพื่อดูลิงก์ใหม่

**ทาง ข ใช้กุญแจ auth key (เหมาะกับการตั้งหลายเครื่อง)**
ที่หน้า admin ไปที่ **Settings** > **Keys** > **Generate auth key** คัดลอกค่าที่ขึ้นต้นด้วย `tskey-auth-` มาใส่ `.env` บรรทัด `TS_AUTHKEY=` แล้วรันคำสั่ง `up` เดียวกัน
กุญแจแสดงครั้งเดียวและหมดอายุตามที่ตั้ง (ค่าเริ่มต้น 90 วัน) หลังเครื่องเข้า tailnet แล้วลบกุญแจออกจาก `.env` ได้ เพราะตัวตนของเครื่องเก็บอยู่ใน volume `tailscale-data`

ตรวจผล

```bash
docker exec tailscale tailscale status
# 100.88.x.x   iot-pi   <บัญชีของคุณ>   linux   -
```

### ขั้นที่ 3 เปิด HTTPS ของ tailnet (ครั้งเดียวต่อบัญชี)

1. หน้า admin ไปที่ **DNS** ตรวจว่า **MagicDNS** เปิดอยู่ (บัญชีใหม่เปิดให้แล้ว ปุ่มจะเขียนว่า Disable MagicDNS)
2. เลื่อนลงไปที่ **HTTPS Certificates** กด **Enable HTTPS** แล้วกด **Enable** ในกล่องยืนยัน
   กล่องยืนยันเตือนว่าชื่อเครื่องที่ขอใบรับรองจะถูกบันทึกในบัญชีสาธารณะของใบรับรอง (Certificate Transparency) จึงอย่าตั้งชื่อเครื่องเป็นข้อมูลลับ
3. รีสตาร์ตคอนเทนเนอร์ให้ขอใบรับรอง

```bash
docker restart tailscale
docker logs tailscale 2>&1 | grep cert
# cert("iot-pi.tailxxxx.ts.net"): got cert
```

ดูชื่อเต็มของเครื่องได้จาก `docker exec tailscale tailscale status --json | grep -m1 DNSName`

### ขั้นที่ 4 ลงแอปบนเครื่องที่จะเปิดดู

ลงแอป Tailscale บนมือถือหรือโน้ตบุ๊ก ล็อกอินด้วยบัญชีเดียวกัน แล้วเปิด

- `https://iot-pi.<ชื่อ tailnet>.ts.net` ได้หน้าล็อกอิน Grafana
- `https://iot-pi.<ชื่อ tailnet>.ts.net:8443/ui` ได้แผงควบคุม Node-RED (ถามชื่อผู้ใช้ operator ตาม `bash setup.sh show`)

ทุกหน้ายังถามรหัสผ่านเหมือนเดิม Tailscale เป็นด่านที่หนึ่ง รหัสของแต่ละโปรแกรมเป็นด่านที่สอง

ถ้าจะให้เพื่อนร่วมทีมเข้าได้ ใช้ **Users** > **Invite users** หรือแชร์เฉพาะเครื่อง Pi ด้วย **Machines** > ปุ่มสามจุดของ iot-pi > **Share**

### ขั้นที่ 5 ให้ปุ่มสั่งปั๊มบน Grafana ใช้ได้ผ่าน Tailscale

ปุ่มบน Grafana ทำงานในเบราว์เซอร์ของผู้กด แล้วเรียก `POST /api/pump` ของ Node-RED ที่ `NODERED_PUBLIC_URL` (บทที่ 8)
เมื่อเปิด Grafana ผ่าน https ที่อยู่นี้ต้องเป็น https ด้วย มิฉะนั้นเบราว์เซอร์ไม่ยอมเรียก (mixed content)

```bash
nano .env      # NODERED_PUBLIC_URL=https://iot-pi.<ชื่อ tailnet>.ts.net:8443
bash setup.sh  # สร้างแดชบอร์ด Grafana ใหม่ด้วยที่อยู่นี้ รหัสเดิมไม่ถูกทับ
docker compose restart grafana
```

ข้อเสียคือปุ่มบน Grafana จะใช้ได้เฉพาะเครื่องที่อยู่ใน tailnet ถ้าใช้ทั้งในวง LAN และข้างนอก ให้เครื่องในวง LAN ลงแอป Tailscale ด้วย จะได้ใช้ที่อยู่เดียวกันทุกที่

### ผลทดสอบจริง 7 ธ.ค. 2569

Pi ในบทที่ 4 บนเน็ตบ้านที่ไม่มี public IP ไม่ได้เปิดพอร์ตที่เราเตอร์ เปิดดูจากโน้ตบุ๊กที่อยู่ใน tailnet เดียวกัน

```
tailscale status           iot-pi 100.88.x.x  linux    (เครื่องที่สอง mac 100.125.x.x)
cert(...ts.net): got cert
https://iot-pi.<tailnet>.ts.net/api/health     -> HTTP 200   (Grafana)
https://iot-pi.<tailnet>.ts.net:8443/          -> HTTP 200   (Node-RED)
https://iot-pi.<tailnet>.ts.net:8443/ui/       -> HTTP 401   (ถามรหัส operator ตามที่ตั้งไว้)
กดปุ่ม "ให้ AI ตัดสินใจ" บน Grafana   -> serial ของ ESP32 จริง  "รับคำสั่ง mode = ai"
กดปุ่ม "กลับโหมด Node-RED"           -> serial ของ ESP32 จริง  "รับคำสั่ง mode = net"
```

![Grafana ที่เปิดผ่าน Tailscale แบบ https กดปุ่มแล้วขึ้นว่า สั่งแล้ว และบอร์ดจริงรับคำสั่ง](images/tailscale-grafana-button.png)

![แผงควบคุม Node-RED บนจอขนาดมือถือ เปิดผ่าน Tailscale พอร์ต 8443](images/tailscale-nodered-mobile.png)

## 5.4 ระดับ 3a Tailscale Funnel เปิดให้คนนอก tailnet เข้าได้ (ชั่วคราว)

Funnel ทำให้ที่อยู่ `https://iot-pi.<ชื่อ tailnet>.ts.net` เปิดได้จากเครื่องใดก็ได้บนอินเทอร์เน็ต โดยไม่ต้องลงแอป
ใช้เมื่อต้องสาธิตให้คนนอกดู แล้ว**ปิดทันทีที่เลิกใช้** เพราะหน้าล็อกอิน Grafana จะเปิดให้ทุกคนลองเดารหัส

1. หน้า admin ไปที่ **Access controls** > **JSON editor** แผงด้านขวาหัวข้อ **Funnel** กด **Add Funnel to policy**
   (ระบบเพิ่มสิทธิ์ `funnel` ให้สมาชิก tailnet และบันทึกให้ทันที) ทำครั้งเดียวต่อบัญชี
2. บน Pi แก้ `tailscale/serve.json` ส่วนท้าย จาก `false` เป็น `true` แล้วรีสตาร์ต

```json
"AllowFunnel": { "${TS_CERT_DOMAIN}:443": true }
```

```bash
docker restart tailscale
docker exec tailscale tailscale funnel status
# https://iot-pi.tailxxxx.ts.net (Funnel on)
#     |-- / proxy http://grafana:3000
# https://iot-pi.tailxxxx.ts.net:8443 (tailnet only)
```

3. รอ 1-3 นาทีให้ชื่อไปถึง DNS สาธารณะ แล้วเปิดจากมือถือที่**ปิดแอป Tailscale** และใช้เน็ตมือถือ
4. เลิกใช้แล้วแก้กลับเป็น `false` และ `docker restart tailscale` สถานะต้องกลับเป็น `(tailnet only)`

คู่มือนี้เปิด Funnel ให้ Grafana เท่านั้น Node-RED พอร์ต 8443 คงเป็น tailnet only เสมอ
เพราะผู้ที่เข้าหน้าแก้ไข Node-RED ได้สั่งรันโค้ดบน Pi ได้

ผลทดสอบจริง 7 ธ.ค. 2569 (เรียกผ่านเส้นทางสาธารณะ ไม่ผ่าน tailnet)

```
เปิด Funnel      grafana via public internet  -> HTTP 200 (เครื่องรับฝั่ง Tailscale 103.84.x.x)
                 nodered 8443 จากข้างนอก       -> เชื่อมไม่ได้ (ถูกต้อง เพราะเป็น tailnet only)
ปิด Funnel แล้ว  grafana via public internet  -> เชื่อมไม่ได้
                 ผ่าน tailnet                  -> HTTP 200 ยังใช้ได้
```

## 5.5 ทดลองเร็วด้วย Cloudflare Quick Tunnel (ไม่ต้องมีบัญชีและโดเมน)

ใช้ทดสอบว่าเปิดออกอินเทอร์เน็ตได้จริง ไม่ใช่สำหรับใช้งานจริง

```bash
cd ~/esp32-mqtt-nodered-ai-course/labs/pi-stack
docker run --rm --network pi-stack_default cloudflare/cloudflared:2026.12.0 \
  tunnel --no-autoupdate --url http://grafana:3000
```

- `--network pi-stack_default` ทำให้ cloudflared อยู่วงเดียวกับบริการใน compose จึงเรียก `grafana:3000` ด้วยชื่อได้
  (ชื่อวงคือชื่อโฟลเดอร์ต่อด้วย `_default` ดูได้ด้วย `docker network ls`)
- รอจนเห็นที่อยู่แบบ `https://คำสุ่ม.trycloudflare.com` แล้วเปิดจากมือถือที่ปิด Wi-Fi (ใช้เน็ตมือถือ) ต้องเห็นหน้าล็อกอิน Grafana
- กด Ctrl+C เพื่อปิด ที่อยู่จะเปลี่ยนทุกครั้งที่เปิดใหม่ ไม่มีการรับประกันว่าจะใช้ได้ตลอด และรับคำขอพร้อมกันได้ไม่เกิน 200

ผลทดสอบจริง 7 ธ.ค. 2569 บน Pi ในบทที่ 4

```
INF Registered tunnel connection connIndex=0 ... location=bkk08 protocol=quic
URL=https://like-friday-kent-robbie.trycloudflare.com      (ที่อยู่สุ่ม ปิดไปแล้ว)
curl https://...trycloudflare.com/api/health   ->  HTTP 200  ผ่านเครื่องของ Cloudflare 104.16.x.x
```

![Grafana ที่เปิดผ่าน Quick Tunnel ข้อมูลจริงจากบอร์ด](images/tunnel-grafana-dashboard.png)

ปุ่มสั่งปั๊มบนแดชบอร์ดจะใช้ไม่ได้ในโหมดนี้ เพราะ `NODERED_PUBLIC_URL` เป็นที่อยู่ในบ้านแบบ http ซึ่งเบราว์เซอร์ที่เปิด Grafana ผ่าน https ไม่ยอมเรียก

## 5.6 ระดับ 3b Cloudflare Tunnel แบบถาวรด้วยโดเมนของตัวเอง

ทางยกระดับเมื่อมีโดเมนและต้องให้คนจำนวนมากเข้าโดยไม่ต้องลงแอป
**สถานะ** หัวข้อนี้เขียนตามเอกสารทางการของ Cloudflare (ตรวจเมื่อ ธ.ค. 2569) ยังไม่ได้ทดสอบกับโดเมนจริง
ส่วนที่ทดสอบแล้วคือตัว tunnel บน Pi ในหัวข้อ 5.5 ซึ่งใช้โปรแกรมตัวเดียวกัน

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

### ขั้นที่ 5 ให้ปุ่มบน Grafana สั่งงานได้

1. แก้ `.env` บรรทัด `NODERED_PUBLIC_URL=https://nodered.example.com` แล้วรัน `bash setup.sh` ให้สร้างแดชบอร์ดใหม่
2. ที่ Cloudflare Access สร้างแอปพลิเคชันเพิ่มอีกหนึ่งตัวสำหรับเส้นทาง `nodered.example.com/api/pump` แล้วใช้นโยบายแบบ **Bypass**
   เหตุผล เบราว์เซอร์ที่เรียกข้ามโดเมนจาก Grafana ไม่ได้ส่งคุกกี้ล็อกอินของ Access ไปด้วย ถ้าไม่ bypass คำขอจะถูกเปลี่ยนเส้นทางไปหน้าล็อกอินแล้วล้ม
   เส้นทางนี้ยังปลอดภัยเพราะ Node-RED ตรวจกุญแจ `X-Api-Key` ทุกครั้ง

ชื่อเมนูบนหน้าเว็บเปลี่ยนได้ตามรุ่น ถ้าหาไม่เจอให้ค้นคำว่า Tunnels หรือ Applications ในช่องค้นหาของ dashboard

## 5.7 ข้อควรระวัง

- ห้ามเปิดหน้าแก้ไข Node-RED ออกอินเทอร์เน็ตโดยไม่มีด่านข้างหน้า (Tailscale tailnet only หรือ Cloudflare Access) ผู้ที่เข้าหน้าแก้ไขได้สั่งรันโค้ดบน Pi ได้
- `TS_AUTHKEY` และ `TUNNEL_TOKEN` คือกุญแจ ใครได้ไปจะนำเครื่องอื่นเข้า tailnet หรือเปิดท่อแทนเครื่องเราได้ ห้ามส่งขึ้น git ถ้าหลุดให้เพิกถอนในหน้า admin แล้วสร้างใหม่
- เครื่องที่เลิกใช้ (มือถือหาย นักศึกษาจบไป) ให้ลบออกที่ Tailscale **Machines** หรือ **Users** ทันที
- ตรวจรายชื่อผู้เข้าใช้ได้ที่ Tailscale **Logs** หรือ Cloudflare **Zero Trust** > **Logs** > **Access**
- เลิกใช้ Tailscale บน Pi ทั้งหมด `docker compose --profile tailscale down` แล้วลบเครื่องออกจากหน้า Machines (ถ้าจะลบตัวตนของเครื่องด้วย ให้ลบ volume `pi-stack_tailscale-data`)
