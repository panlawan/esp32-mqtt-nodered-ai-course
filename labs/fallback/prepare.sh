#!/bin/bash
# เตรียมชุดสำรองก่อนวันอบรม ต้องรันตอนที่ยังมีอินเทอร์เน็ต
# เหตุผล: ถ้ารอให้เน็ตล่มก่อน จะดึง image และติดตั้ง node-red-dashboard ไม่ได้แล้ว
# วิธีใช้:  bash prepare.sh
set -e
cd "$(dirname "$0")"
docker compose pull
docker compose up -d
docker compose exec -T nodered sh -c 'cd /data && npm install --no-audit --no-fund --no-update-notifier node-red-dashboard@3.6.6'
docker compose restart nodered
echo "พร้อมใช้ เปิด http://localhost:1880 แล้ว import ../day3/flow_dashboard.json"
echo "ปิดเก็บไว้ก่อนได้ด้วย docker compose stop (ห้ามใช้ down -v เพราะจะลบ palette ที่ติดตั้งไว้)"
