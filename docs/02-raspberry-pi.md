# บทที่ 2 ติดตั้ง Raspberry Pi OS

เป้าหมายของบทนี้ คือ Raspberry Pi ที่บูตได้ ต่อเครือข่ายได้ SSH เข้าได้จากคอมพิวเตอร์ และมีไอพีคงที่

## 2.1 เขียนระบบปฏิบัติการลงการ์ด SD ด้วย Raspberry Pi Imager

1. ดาวน์โหลด Raspberry Pi Imager จาก <https://www.raspberrypi.com/software/> ติดตั้งบนคอมพิวเตอร์
2. เสียบการ์ด microSD (หรือ SSD) เข้าคอมพิวเตอร์ แล้วเปิด Imager
3. เลือกตามตารางนี้

| ขั้น | เลือก | เหตุผล |
|---|---|---|
| Device | Raspberry Pi 5 หรือ Raspberry Pi 4 ตามที่มี | Imager จะกรองระบบที่ใช้ได้ให้ |
| Operating System | Raspberry Pi OS (other) แล้ว **Raspberry Pi OS Lite (64-bit)** | ไม่มีหน้าจอกราฟิก ประหยัดแรมให้ฐานข้อมูล และ image ของ Docker ส่วนใหญ่ต้องการ 64 บิต |
| Storage | การ์ดที่เสียบ | ระวังเลือกผิดลูก ข้อมูลในลูกที่เลือกจะถูกลบทั้งหมด |

4. ตั้งค่าล่วงหน้า (OS customisation) ก่อนเขียน **ห้ามข้าม** เพราะ Lite ไม่มีหน้าจอให้ตั้งทีหลัง
   ใน Imager รุ่น 1.8 กด Next แล้วเลือก Edit settings ส่วนรุ่น 2.x จะเป็นหน้าตั้งค่าต่อเนื่องในตัวช่วย

| หัวข้อ | ค่าที่ใส่ |
|---|---|
| Hostname | `iot-pi` |
| Username / Password | ชื่อผู้ใช้ `pi` และรหัสผ่านที่เดายาก (จดเก็บไว้) |
| Wireless LAN | ชื่อและรหัส Wi-Fi ถ้าไม่ได้ต่อสาย LAN และเลือกประเทศ `TH` |
| Locale | Time zone `Asia/Bangkok` Keyboard `us` |
| Services | เปิด **Enable SSH** เลือก Use password authentication |

5. กด Write แล้วรอจนเขียนและตรวจสอบเสร็จ (5-15 นาที)
6. ใส่การ์ดเข้า Raspberry Pi ต่อสาย LAN (ถ้ามี) แล้วเสียบไฟ รอบูตครั้งแรกราว 2 นาที

## 2.2 SSH เข้าเครื่อง

เปิด Terminal (macOS) หรือ PowerShell (Windows 10/11 มี ssh ในตัวแล้ว)

```bash
ssh pi@iot-pi.local
```

- ครั้งแรกจะถามว่าเชื่อเครื่องนี้ไหม พิมพ์ `yes`
- ถ้าหา `iot-pi.local` ไม่เจอ ให้ดูไอพีของ Pi จากหน้าเว็บของเราเตอร์ (หัวข้อ DHCP client list) แล้วใช้ `ssh pi@<ไอพี>` แทน
  Windows บางเครื่องไม่รู้จักชื่อ `.local` จนกว่าจะติดตั้ง Bonjour (มากับ iTunes) หรือใช้ไอพีตรง

ผ่านเมื่อเห็นพรอมต์ `pi@iot-pi:~ $`

## 2.3 อัปเดตระบบ

```bash
sudo apt update && sudo apt full-upgrade -y
sudo apt install -y git curl
sudo reboot
```

ทำทุกครั้งหลังลงเครื่องใหม่ เพราะ image บนเว็บอาจเก่าหลายเดือน และแพตช์ความปลอดภัยออกเป็นประจำ

## 2.4 ทำให้ไอพีของ Pi คงที่

ESP32 ต้องรู้ไอพีของ broker แน่นอน ถ้าไอพีของ Pi เปลี่ยนหลังไฟดับ บอร์ดทุกตัวจะต่อไม่ติด

**วิธีที่แนะนำ จองไอพีที่เราเตอร์ (DHCP reservation)**
เข้าหน้าเว็บเราเตอร์ หาเมนู DHCP / LAN / Address Reservation แล้วผูก MAC ของ Pi กับไอพีที่ต้องการ
ดู MAC ด้วย `ip link` (บรรทัด `link/ether` ของ `eth0` หรือ `wlan0`) วิธีนี้ไม่ต้องแก้อะไรบน Pi และไม่ชนกับเครื่องอื่น

**วิธีตั้งบน Pi เอง** (เมื่อเข้าเราเตอร์ไม่ได้) Raspberry Pi OS รุ่นปัจจุบันใช้ NetworkManager

```bash
nmcli -t -f NAME,DEVICE con show --active        # ดูชื่อการเชื่อมต่อ เช่น "Wired connection 1" หรือ "preconfigured"
sudo nmcli con mod "Wired connection 1" \
  ipv4.method manual ipv4.addresses 192.168.1.50/24 \
  ipv4.gateway 192.168.1.1 ipv4.dns "1.1.1.1 8.8.8.8"
sudo nmcli con up "Wired connection 1"
```

เปลี่ยน `192.168.1.50` และ `192.168.1.1` ให้ตรงกับวงของเครือข่ายตัวเอง และเลือกไอพีที่อยู่นอกช่วงแจกอัตโนมัติของเราเตอร์
ถ้าใช้ Wi-Fi ชื่อการเชื่อมต่อที่ Imager สร้างคือ `preconfigured`

ตรวจผล

```bash
hostname -I        # ต้องเห็น 192.168.1.50
ping -c 3 1.1.1.1  # ต้องออกอินเทอร์เน็ตได้
```

## 2.5 ตรวจความพร้อมก่อนไปบทถัดไป

| ข้อ | คำสั่ง | ผลที่ต้องเห็น |
|---|---|---|
| 1 | `uname -m` | `aarch64` (ระบบ 64 บิต) |
| 2 | `hostname -I` | ไอพีคงที่ที่ตั้งไว้ |
| 3 | `df -h /` | พื้นที่ว่างเหลือมากกว่า 10 GB |
| 4 | `vcgencmd get_throttled` | `throttled=0x0` ถ้าไม่ใช่ 0 แปลว่าไฟเลี้ยงไม่พอ ให้เปลี่ยนอะแดปเตอร์ |
| 5 | `timedatectl` | Time zone เป็น Asia/Bangkok และ System clock synchronized: yes |

## 2.6 ความปลอดภัยพื้นฐาน

- เปลี่ยนรหัสผ่านถ้าเผลอตั้งง่าย `passwd`
- ถ้าจะ SSH จากเครื่องเดิมประจำ ใช้กุญแจแทนรหัสผ่าน บนคอมพิวเตอร์สั่ง `ssh-keygen -t ed25519` แล้ว `ssh-copy-id pi@iot-pi.local`
- ไม่ต้องเปิดพอร์ตใดที่เราเตอร์ การเข้าจากนอกบ้านใช้ Cloudflare Tunnel ในบทที่ 5
