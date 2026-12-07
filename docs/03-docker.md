# บทที่ 3 ติดตั้ง Docker และ Docker Compose

## 3.1 ทำไมใช้ Docker

ถ้าติดตั้ง Mosquitto Node-RED InfluxDB Grafana ลงเครื่องตรงๆ ทีละตัว จะเจอปัญหารุ่น Node.js ไม่ตรง ไฟล์ตั้งค่ากระจาย และถอนการติดตั้งยาก
Docker บรรจุแต่ละบริการพร้อมทุกอย่างที่มันต้องใช้ไว้ในคอนเทนเนอร์ของตัวเอง
ไฟล์ `docker-compose.yml` ไฟล์เดียวบอกว่าระบบมีอะไรบ้าง ตั้งค่าอย่างไร ต่อกันอย่างไร ย้ายไป Pi ตัวใหม่ก็คัดลอกโฟลเดอร์ไปแล้วสั่งคำสั่งเดียว

| คำ | ความหมาย |
|---|---|
| image | แม่แบบของโปรแกรม เช่น `eclipse-mosquitto:2.0.23` ดาวน์โหลดครั้งเดียว |
| container | ตัวที่กำลังรันจริงจาก image หนึ่งตัว |
| volume | ที่เก็บข้อมูลถาวรนอกคอนเทนเนอร์ ลบคอนเทนเนอร์แล้วข้อมูลไม่หาย |
| compose | เครื่องมือรันหลายคอนเทนเนอร์พร้อมกันจากไฟล์ `docker-compose.yml` |

## 3.2 ติดตั้ง

SSH เข้า Pi แล้วสั่ง

```bash
curl -fsSL https://get.docker.com -o get-docker.sh
sudo sh get-docker.sh
sudo usermod -aG docker $USER     # ให้ผู้ใช้ pi สั่ง docker ได้โดยไม่ต้อง sudo
exit                              # ออกแล้ว SSH เข้าใหม่ สิทธิ์กลุ่มจึงมีผล
```

สคริปต์ `get-docker.sh` เป็นสคริปต์ทางการของ Docker ติดตั้ง Docker Engine และปลั๊กอิน Compose ให้ครบ
ถ้าต้องการอ่านก่อนรัน ให้เปิดไฟล์ด้วย `less get-docker.sh`

## 3.3 ตรวจสอบ

```bash
docker run --rm hello-world
docker compose version
```

ผ่านเมื่อเห็นข้อความ `Hello from Docker!` และรุ่นของ Docker Compose (v2 ขึ้นไป)

ผลจริงบนเครื่องทดสอบ

```
$ docker run --rm hello-world
Unable to find image 'hello-world:latest' locally
latest: Pulling from library/hello-world
58dee6a49ef1: Pull complete
Status: Downloaded newer image for hello-world:latest

Hello from Docker!
This message shows that your installation appears to be working correctly.

$ docker compose version
Docker Compose version v2.24.6
$ docker version --format '{{.Server.Version}} {{.Server.Os}}/{{.Server.Arch}}'
25.0.3 linux/arm64
$ id -nG
pi adm dialout ... docker gpio i2c spi        <- ต้องมีคำว่า docker
```

บรรทัด `Unable to find image ... locally` ไม่ใช่ข้อผิดพลาด แปลว่ายังไม่เคยมี image นี้ในเครื่อง Docker จึงดาวน์โหลดให้เอง
ทดสอบเสร็จแล้วลบ image ที่ไม่ใช้ได้ด้วย `docker rmi hello-world`

ถ้าเห็น `permission denied while trying to connect to the Docker daemon socket` แปลว่าสิทธิ์กลุ่ม docker ยังไม่มีผล ให้ `exit` แล้ว SSH เข้าใหม่
ถ้ายังไม่หาย ตรวจด้วย `id -nG` ว่ามีคำว่า docker หรือไม่
Docker เปิดเองทุกครั้งที่บูต และคอนเทนเนอร์ที่ตั้ง `restart: unless-stopped` จะกลับมาเองหลังไฟดับ

## 3.4 คำสั่งที่ใช้บ่อย

| คำสั่ง | ใช้ทำอะไร |
|---|---|
| `docker compose up -d` | เปิดทุกบริการเบื้องหลัง |
| `docker compose ps` | ดูว่าแต่ละบริการรันอยู่ไหม |
| `docker compose logs -f nodered` | ดู log ของบริการหนึ่งต่อเนื่อง กด Ctrl+C เพื่อออก |
| `docker compose restart grafana` | รีสตาร์ตบริการเดียว |
| `docker compose down` | ปิดและลบคอนเทนเนอร์ (ข้อมูลใน volume ยังอยู่) |
| `docker compose pull && docker compose up -d` | อัปเดตเป็นรุ่นที่ระบุในไฟล์ |
| `docker stats` | ดูการใช้ CPU และแรมของแต่ละบริการ |

**ห้ามใช้ `docker compose down -v`** เว้นแต่ตั้งใจล้างทุกอย่าง เพราะ `-v` ลบ volume ซึ่งมีฐานข้อมูลและแดชบอร์ดอยู่

## 3.5 อ่านผลของคำสั่งให้เป็น

ผลจริงของ `docker compose ps` หลังทำบทที่ 4 และ 5 เสร็จ

```
NAME        IMAGE                          STATUS                  PORTS
grafana     grafana/grafana-oss:12.4.3     Up 3 hours              0.0.0.0:3000->3000/tcp
influxdb    influxdb:2.7                   Up 16 hours             0.0.0.0:8086->8086/tcp
mosquitto   eclipse-mosquitto:2.0.23       Up 16 hours             192.168.100.178:1883->1883/tcp
nodered     pi-stack-nodered:5.0.10        Up 16 hours (healthy)   0.0.0.0:1880->1880/tcp
tailscale   tailscale/tailscale:v1.104.4   Up 3 hours
```

| ช่อง | อ่านอย่างไร |
|---|---|
| STATUS `Up 16 hours` | รันต่อเนื่องมา 16 ชั่วโมง ถ้าเห็น `Restarting` หรือ `Up 5 seconds` ซ้ำทุกครั้งที่ดู แปลว่าล้มวน ให้ดู `docker compose logs <ชื่อ>` |
| `(healthy)` | บริการผ่านการตรวจสุขภาพที่กำหนดไว้ในตัว image (Node-RED มี ตัวอื่นไม่มีจึงไม่แสดง) |
| PORTS `0.0.0.0:3000->3000/tcp` | พอร์ต 3000 ของ Pi ส่งต่อเข้าคอนเทนเนอร์ เปิดจากทุกการ์ดเครือข่าย |
| PORTS `192.168.100.178:1883->...` | เปิดเฉพาะไอพีนี้ (ตั้งใน override ของบทที่ 4 เมื่อพอร์ตชน) |
| PORTS ว่าง | ไม่เปิดพอร์ตออกนอกเครื่อง เช่น tailscale ที่ต่อออกไปเองอย่างเดียว |

ผลจริงของ `docker system df` ดูว่า Docker ใช้พื้นที่การ์ดไปเท่าไร

```
TYPE            TOTAL     ACTIVE    SIZE      RECLAIMABLE
Images          16        13        2.526GB   768MB (30%)
Local Volumes   15        10        376.8MB   197.2MB (52%)
```

ช่อง RECLAIMABLE คือส่วนที่ไม่ได้ใช้แล้ว ลบได้ด้วย `docker image prune` (ลบเฉพาะ image ที่ไม่มีคอนเทนเนอร์ใช้)
ห้ามใช้ `docker volume prune` หรือ `docker system prune --volumes` บนเครื่องที่มีข้อมูลจริง เพราะ volume ของบริการที่ปิดอยู่ชั่วคราวจะถูกลบด้วย

## 3.6 (แนะนำ) จำกัดขนาด log

ค่าเริ่มต้นของ Docker เก็บ log ของคอนเทนเนอร์ไม่จำกัดขนาด บริการที่พิมพ์ log ถี่ๆ เป็นเดือนจะกินการ์ด SD จนเต็ม
สร้างไฟล์ `/etc/docker/daemon.json` ให้เก็บไม่เกิน 3 ไฟล์ ไฟล์ละ 10 MB ต่อคอนเทนเนอร์

```bash
sudo tee /etc/docker/daemon.json <<'EOF'
{ "log-driver": "json-file", "log-opts": { "max-size": "10m", "max-file": "3" } }
EOF
sudo systemctl restart docker
```

ค่านี้มีผลกับคอนเทนเนอร์ที่สร้างใหม่ ของเดิมให้สร้างใหม่ด้วย `docker compose up -d --force-recreate`
ถ้าเครื่องมี `daemon.json` อยู่แล้ว ให้เปิดแก้เพิ่มสองค่านี้ อย่าเขียนทับ
สถานะ ไม่ได้ทดลองบนเครื่องทดสอบ เพราะการรีสตาร์ต Docker กระทบบริการอื่นของเครื่องนั้น
