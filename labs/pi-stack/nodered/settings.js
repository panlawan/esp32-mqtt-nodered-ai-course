// settings.js ของ Node-RED ในชุด pi-stack  (setup.sh คัดลอกไปไว้ที่ nodered/data/settings.js)
// ค่าลับทั้งหมดอ่านจากตัวแปรสภาพแวดล้อมที่ docker-compose ส่งมาจาก .env ไม่มีรหัสอยู่ในไฟล์นี้

// ป้องกันหน้าแผงควบคุม /ui ด้วยชื่อผู้ใช้และรหัส (Basic Auth)
// หน้าแก้ไขใช้ adminAuth แยกต่างหาก ผู้ควบคุมหน้างานจึงดูแผงได้โดยไม่ต้องได้สิทธิ์แก้ flow
function uiAuth(req, res, next) {
    const u = process.env.UI_USER, p = process.env.UI_PASS;
    if (!u || !p) return next();
    const [scheme, value] = (req.headers.authorization || '').split(' ');
    if (scheme === 'Basic' && value) {
        const [user, ...rest] = Buffer.from(value, 'base64').toString().split(':');
        if (user === u && rest.join(':') === p) return next();
    }
    res.set('WWW-Authenticate', 'Basic realm="dashboard"');
    res.status(401).send('Authentication required');
}

module.exports = {
    flowFile: 'flows.json',
    credentialSecret: process.env.NODE_RED_CREDENTIAL_SECRET,   // ใช้เข้ารหัสรหัสผ่านใน flows_cred.json
    uiPort: process.env.PORT || 1880,

    // ล็อกอินหน้าแก้ไข flow  ผู้ใช้ admin  รหัสเก็บเป็นค่า bcrypt ใน NR_ADMIN_HASH (setup.sh สร้างให้)
    adminAuth: process.env.NR_ADMIN_HASH ? {
        type: 'credentials',
        users: [{ username: 'admin', password: process.env.NR_ADMIN_HASH, permissions: '*' }]
    } : undefined,

    // ให้เบราว์เซอร์ที่เปิด Grafana เรียก POST /api/pump ข้ามโดเมนได้ (ปุ่มสั่งปั๊มบน Grafana)
    // ปลอดภัยพอเพราะ flow ตรวจส่วนหัว X-Api-Key ทุกครั้ง
    httpNodeCors: { origin: '*', methods: 'GET,POST,OPTIONS', allowedHeaders: 'Content-Type,X-Api-Key' },

    ui: { path: 'ui', middleware: uiAuth },

    // จำค่าใน context ลงดิสก์ รีสตาร์ตแล้วสถานะปั๊มและค่าล่าสุดไม่หาย
    contextStorage: { default: { module: 'localfilesystem' } },

    functionExternalModules: false,
    exportGlobalContextKeys: false,
    logging: { console: { level: 'info', metrics: false, audit: false } },
    editorTheme: { projects: { enabled: false }, tours: false }
};
