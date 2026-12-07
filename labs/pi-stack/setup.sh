#!/usr/bin/env bash
# ตั้งค่าชุด pi-stack ครั้งแรก และใช้ซ้ำเมื่อเพิ่มบอร์ดใหม่ได้ (รันซ้ำได้ ไม่ทับรหัสเดิม)
#
#   bash setup.sh              สร้าง .env รหัสสุ่ม  ผู้ใช้ MQTT  เปิดระบบ  และ deploy flow ตั้งต้น
#   bash setup.sh show         แสดงรหัสทั้งหมดที่ต้องใช้ (ชื่อผู้ใช้ รหัส ที่อยู่)
#
# ทำไมต้องสุ่มรหัส  ตัวอย่างบนอินเทอร์เน็ตมักใช้ admin/admin ซึ่งเป็นสิ่งแรกที่คนอื่นลอง
# เมื่อเปิดระบบออกอินเทอร์เน็ตด้วย Cloudflare Tunnel รหัสที่เดาได้คือประตูที่เปิดทิ้งไว้
set -euo pipefail
cd "$(dirname "$0")"

MOSQ_IMG=eclipse-mosquitto:2.0.23

# || true เพราะ tr ถูกตัดท่อเมื่อ head ได้ครบแล้ว ซึ่งปกติ แต่ pipefail จะนับเป็นข้อผิดพลาด
rand() { LC_ALL=C tr -dc 'A-Za-z0-9' </dev/urandom 2>/dev/null | head -c "${1:-20}" || true; }
myip() { hostname -I 2>/dev/null | awk '{print $1}' || true; }

show() {
  # ใช้ไอพีของเครื่องนี้ ถ้าหาไม่ได้จึงดึงจาก NODERED_PUBLIC_URL (ซึ่งอาจเป็นที่อยู่ Tunnel)
  ip="$(myip)"; if [ -z "$ip" ]; then ip="${NODERED_PUBLIC_URL#http://}"; ip="${ip%%:*}"; fi
  echo
  echo "Node-RED แก้ไข     http://$ip:1880        ผู้ใช้ admin     รหัส $NR_ADMIN_PASS"
  echo "Node-RED แผงควบคุม http://$ip:1880/ui     ผู้ใช้ $UI_USER  รหัส $UI_PASS"
  echo "Grafana            http://$ip:3000        ผู้ใช้ admin     รหัส $GRAFANA_PASSWORD"
  echo "InfluxDB           http://$ip:8086        ผู้ใช้ admin     รหัส $INFLUX_PASSWORD"
  echo "MQTT               $ip พอร์ต 1883"
  for dev in $MQTT_DEVICES; do var="MQTT_PASS_${dev//-/_}"; echo "  บอร์ด $dev        MQTT_USER \"$dev\"  MQTT_PASS \"${!var}\""; done
  echo "กุญแจ API ควบคุม   X-Api-Key: $CONTROL_KEY"
}

# ---------- 1. สร้าง .env ครั้งแรก ----------
if [ ! -f .env ]; then
  ip="$(myip)"; [ -n "$ip" ] || ip="$(ipconfig getifaddr en0 2>/dev/null || echo 127.0.0.1)"
  cat > .env <<EOF
# สร้างโดย setup.sh $(date '+%Y-%m-%d %H:%M')  ห้ามแชร์หรือส่งขึ้น git
INFLUX_ORG=iot
INFLUX_BUCKET=tank
INFLUX_PASSWORD=$(rand 20)
INFLUX_TOKEN=$(rand 40)
MQTT_NODERED_PASS=$(rand 20)
MQTT_DEVICES=esp32-07
NR_ADMIN_PASS=$(rand 16)
NR_CREDENTIAL_SECRET=$(rand 32)
UI_USER=operator
UI_PASS=$(rand 12)
CONTROL_KEY=$(rand 32)
GRAFANA_PASSWORD=$(rand 16)
NODERED_PUBLIC_URL=http://$ip:1880
TUNNEL_TOKEN=
TS_AUTHKEY=
EOF
  chmod 600 .env
  echo "สร้าง .env แล้ว"
fi

# .env ที่สร้างจากรุ่นก่อนยังไม่มีบรรทัดนี้ เติมให้ docker compose จะได้ไม่เตือนว่าตัวแปรว่าง
grep -q '^TS_AUTHKEY=' .env || echo 'TS_AUTHKEY=' >> .env

# อ่านค่าใน .env มาใช้ในสคริปต์นี้
set -a; . ./.env; set +a
if [ "${1:-}" = show ]; then show; exit 0; fi

# ---------- 2. รหัส MQTT ของบอร์ดแต่ละตัว ----------
# ชื่อผู้ใช้ = DEVICE_ID เพราะ aclfile ให้สิทธิ์ตามชื่อ (pattern iot/+/%u/#)
for dev in $MQTT_DEVICES; do
  var="MQTT_PASS_${dev//-/_}"
  if [ -z "${!var:-}" ]; then
    pw="$(rand 16)"; echo "$var=$pw" >> .env; printf -v "$var" '%s' "$pw"
    echo "สร้างรหัส MQTT ของ $dev"
  fi
done

# ---------- 3. รหัสผ่านหน้าแก้ไข Node-RED เก็บเป็น bcrypt ----------
if [ -z "${NR_ADMIN_HASH:-}" ]; then
  hash="$(docker run --rm --entrypoint node nodered/node-red:5.0.10-24 \
          -e "console.log(require('/usr/src/node-red/node_modules/bcryptjs').hashSync(process.argv[1], 8))" "$NR_ADMIN_PASS")"
  # ครอบด้วยเครื่องหมายคำพูดเดี่ยว เพราะ bcrypt มีตัว $ ซึ่ง docker compose จะตีความเป็นตัวแปร
  echo "NR_ADMIN_HASH='$hash'" >> .env
  NR_ADMIN_HASH="$hash"
fi

# ---------- 4. ไฟล์ผู้ใช้ของ Mosquitto ----------
# สร้างใหม่ทุกครั้งจาก .env จึงเพิ่มบอร์ดได้ด้วยการแก้ MQTT_DEVICES แล้วรันสคริปต์นี้ซ้ำ
args="nodered $MQTT_NODERED_PASS"
for dev in $MQTT_DEVICES; do var="MQTT_PASS_${dev//-/_}"; args="$args $dev ${!var}"; done
docker run --rm -e ARGS="$args" -v "$PWD/mosquitto/config:/mosquitto/config" $MOSQ_IMG sh -c '
  set -- $ARGS
  rm -f /mosquitto/config/passwd; touch /mosquitto/config/passwd
  while [ $# -ge 2 ]; do mosquitto_passwd -b /mosquitto/config/passwd "$1" "$2"; shift 2; done
  chown mosquitto:mosquitto /mosquitto/config/passwd /mosquitto/config/aclfile
  chmod 0700 /mosquitto/config/passwd /mosquitto/config/aclfile'
echo "ผู้ใช้ MQTT: nodered $MQTT_DEVICES"

# ---------- 5. ไฟล์ตั้งต้นของ Node-RED และ Grafana ----------
mkdir -p nodered/data grafana/dashboards
[ -f nodered/data/settings.js ] || cp nodered/settings.js nodered/data/settings.js
# แทนค่าที่อยู่ Node-RED และกุญแจควบคุมลงในแดชบอร์ด Grafana (ไฟล์ผลลัพธ์อยู่บน Pi เท่านั้น ไม่ขึ้น git)
sed -e "s#__NODERED_PUBLIC_URL__#${NODERED_PUBLIC_URL}#g" -e "s#__CONTROL_KEY__#${CONTROL_KEY}#g" -e "s#__INFLUX_BUCKET__#${INFLUX_BUCKET}#g" \
    grafana/tank.template.json > grafana/dashboards/tank.json

# ---------- 6. เปิดระบบ ----------
docker compose up -d --build
docker kill -s HUP mosquitto >/dev/null 2>&1 || true     # ให้ Mosquitto อ่านรายชื่อผู้ใช้ใหม่โดยไม่ตัดการเชื่อมต่อ

# ---------- 7. deploy flow ตั้งต้นครั้งแรก ----------
# deploy ผ่าน API แทนการคัดลอกไฟล์ เพราะ Node-RED ต้องเข้ารหัสชื่อผู้ใช้และรหัส MQTT ให้เอง
if [ ! -s nodered/data/flows.json ]; then
  printf "รอ Node-RED พร้อม"
  for i in $(seq 1 60); do curl -s -o /dev/null http://localhost:1880/ && break; printf "."; sleep 2; done; echo
  token="$(curl -s -X POST http://localhost:1880/auth/token \
            --data-urlencode client_id=node-red-admin --data-urlencode grant_type=password \
            --data-urlencode scope='*' --data-urlencode username=admin --data-urlencode "password=$NR_ADMIN_PASS" |
           sed -E 's/.*"access_token":"([^"]+)".*/\1/')"
  code="$(curl -s -o /dev/null -w '%{http_code}' -X POST http://localhost:1880/flows \
            -H "Authorization: Bearer $token" -H 'Content-Type: application/json' \
            -H 'Node-RED-Deployment-Type: full' --data @nodered/flow_pi.json)"
  echo "deploy flow ตั้งต้น: HTTP $code (204 = สำเร็จ)"
fi

# ---------- 8. สรุป ----------
show
echo
echo "เสร็จแล้ว ดูรหัสอีกครั้งได้ด้วย  bash setup.sh show"
