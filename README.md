# 🤖 BalanceBot — Kelompok 17 (Two-Wheeled Self-Balancing Robot)

Final Project **Praktikum Sistem Tertanam 2026/2027** — **Lab B401, Departemen Teknik Komputer ITS**.

Robot penyeimbang dua roda (*inverted pendulum*) berbasis **ESP32-DevKitC (38-Pin)** dengan arsitektur **Dual-Core FreeRTOS**, **1D Kalman Filter + Closed-Loop PID (`250 Hz`)**, **PWM Ultrasonik `16 kHz`** (senyap), sasis **3D Print 3-Level Full M3**, serta **Dashboard WiFi & Joystick Analog 100% Offline** (`http://192.168.4.1`) sebagai pengganti OLED dan remote nirkabel.

---

## 👥 Identitas Kelompok 17

| Nama | NRP | Peran |
| :--- | :--- | :--- |
| *(Isi Nama Anggota 1)* | *(NRP)* | Hardware, Sasis 3D & Perakitan |
| *(Isi Nama Anggota 2)* | *(NRP)* | Wiring PCB, Power & Kalibrasi |
| *(Isi Nama Anggota 3)* | *(NRP)* | Firmware ESP32, PID & Web Dashboard |

---

## 📐 Spesifikasi Fisik & Kepatuhan Aturan Lab B401

| Parameter | Nilai Robot Kelompok 17 | Batas Lab B401 | Status |
| :--- | :--- | :--- | :---: |
| **Lebar Total (Roda–Roda)** | `19,0 cm` | `≤ 20,0 cm` | ✅ Lolos |
| **Tinggi Total (ke ESP32)** | `20,1 cm` | `≤ 30,0 cm` | ✅ Lolos |
| **Kedalaman Sasis** | `9,6 cm` | — | ✅ Ringkas |
| **Penggerak** | `2× Motor TT Kuning 1:48 Dual-Shaft` + `2× Roda 65 mm` | 2 roda diferensial | ✅ Lolos |
| **Sumber Daya** | Full Baterai `2× 18650 (2S, 7,4–8,4 V)` di atas trek | Full battery power | ✅ Lolos |
| **Kontrol Nirkabel** | WiFi AP **`BalanceBot-Kelompok17`** (Joystick & WASD) | Wajib wireless remote | ✅ Lolos |

---

## 🏗️ Arsitektur Sistem

```mermaid
flowchart LR
    BAT["Baterai 2S 18650<br/>7.4V - 8.4V"] --> SW["Saklar SW1"]
    SW --> L298["Driver L298N<br/>+ C1 1000uF / C2 100nF"]
    SW --> BUCK["Stepdown MP1584EN<br/>+5.65V"]
    SW --> DIV["Pembagi Tegangan<br/>R1 22k / R2 10k"]

    BUCK -->|"VSS +5V"| L298
    BUCK -->|"via D1 1N4002 + C3 470uF"| ESP["ESP32-DevKitC 38-Pin<br/>Core 1: PID 250Hz<br/>Core 0: WiFi AP"]
    DIV -->|"GPIO 35 (ADC1)"| ESP

    IMU["MPU6500 (GY-6500)<br/>I2C 3.3V + C4 100nF"] <-->|"SDA 21 / SCL 22"| ESP
    ESP -->|"PWM 16kHz + Arah<br/>ENA/IN1-4/ENB"| L298
    L298 -->|"OUT1-4 + C5/C6 100nF"| MOT["2x Motor TT 1:48<br/>+ Roda 65mm"]
    ESP <-->|"WiFi AP 192.168.4.1"| UI["Laptop / HP Chrome<br/>Joystick, WASD, Live PID"]
```

---

## 🔌 Komponen Utama & Pinout (`ESP32-DevKitC 38-Pin`)

> **Catatan Keamanan Pin:** Seluruh pin Flash internal (`GPIO 6–11`) tidak digunakan, dan pembacaan baterai memakai `GPIO 35` (`ADC1`) sehingga 100% aman berjalan bersamaan dengan WiFi.

| Fungsi | Pin ESP32 | Posisi di DevKitC 38-Pin | Keterangan Hardware |
| :--- | :--- | :--- | :--- |
| **Motor Kiri (L298N A)** | `ENA = 32`, `IN1 = 33`, `IN2 = 25` | Pin 7, 8, 9 Kiri | `ENA` + resistor pull-down `R4 10 kΩ` |
| **Motor Kanan (L298N B)** | `IN3 = 26`, `IN4 = 27`, `ENB = 18` | Pin 10–11 Kiri, Pin 9 Kanan | `ENB` + resistor pull-down `R5 10 kΩ` |
| **IMU MPU6500 (I2C)** | `SDA = 21`, `SCL = 22`, `3V3` | Pin 6 & 3 Kanan, Pin 1 Kiri | Wajib `3,3 V` + decoupling `C4 100 nF` |
| **Monitor Baterai 2S** | `ADC = 35` (`ADC1_CH7`) | Pin 6 Kiri | `R1 = 22 kΩ` (+VBAT), `R2 = 10 kΩ` (GND), maks `2,63 V` |
| **Daya Logika ESP32** | `5V0` & `GND` | Pin 19 & 14 Kiri, Pin 1 & 7 Kanan | Dari `MP1584EN` via `D1 (1N4002)` + `Elco C3 470 µF` |
| **LED Status Onboard** | `GPIO 2` | Pin 15 Kanan | Nyala terus = `ARMED`, kedip pelan = `STANDBY`, kedip cepat = `WARNING` |

**Komponen Proteksi & Anti-Noise:**
- **Dioda `D1 (1N4002)`:** Mencegah arus balik dari stepdown ke port USB laptop saat debugging.
- **Elco `C1 (1000 µF/25V)` & `C3 (470 µF/16V)`:** Meredam lonjakan arus start motor agar ESP32 bebas *brownout/reset*.
- **Keramik `C5 & C6 (100 nF)`:** Disolder menyilang langsung di kaki tembaga kedua Motor TT Kuning (+ lem tembak) untuk menekan EMI *brushed DC* agar bus I2C MPU6500 tidak hang.

---

## 🧠 Fitur & Arsitektur Firmware (Dual-Core FreeRTOS)

Proyek ini **tidak memerlukan library pihak ketiga** (hanya menggunakan bawaan `esp32` Arduino Core: `Wire.h`, `WiFi.h`, `WebServer.h`, `Preferences.h`) dan otomatis kompatibel dengan **ESP32 Core v2.x maupun v3.x**.

- **Core 1 — Real-Time Control Task (`250 Hz` / `4 ms` deterministik via `vTaskDelayUntil`):**
  - **Bare-Metal I2C Driver `MPU6500`** (`100 kHz`, Hardware DLPF `20 Hz`, auto-detect `WHO_AM_I` & posisi chip terbalik `flipZ_`, serta *Auto-Recovery I2C* & *Auto-Reconnect* tiap 2 detik).
  - **Sensor Fusion:** **1D Kalman Filter** dan **Complementary Filter** (bisa dipilih secara live dari browser).
  - **Closed-Loop PID:** *Derivative-on-Measurement* dengan Low-Pass Filter `15 Hz` pada gyro (anti-jitter) + *Anti-Windup Integral Clamping*.
  - **Driver L298N Ultrasonik `16 kHz`:** Menghilangkan bunyi dengung (`nging`) motor + kompensasi *deadzone* halus + trim kiri/kanan + invert polaritas motor.
  - **Proteksi Keamanan:** *Fall-Detection* otomatis mematikan motor bila `|pitch| > 42°`, alarm baterai rendah `≤ 6,60 V`, cut-off baterai kritis `≤ 6,30 V`, dan *failsafe* remote `450 ms`.
- **Core 0 — WiFi AP, Web Server & Flash NVS:**
  - Terisolasi penuh dari loop PID Core 1 dengan proteksi *thread-safe spinlock* (`portMUX_TYPE`).
  - **Dashboard Chrome 100% Offline (`http://192.168.4.1`):**
    - Grafik osiloskop real-time (**Pitch**, **Target**, **Output PID**) + siluet animasi kemiringan robot.
    - **Joystick Analog Interaktif** (layar sentuh HP & mouse laptop) + **Keyboard `W/A/S/D`** + **`SPASI` Stop Darurat**.
    - **Live Tuning PID** (`Kp`, `Ki`, `Kd`, `Setpoint`, `Deadzone`, `Trim`, `Filter`) + **Simpan Permanen ke Flash NVS (`Preferences`)**.
    - **Panel Diagnostik Meja:** Tes roda kiri/kanan, balik polaritas motor, pindah sumbu IMU (`X`/`Y`), dan tampilan raw akselerometer (`Ax/Ay/Az`).

---

## 📁 Struktur Repository

```text
self-balancing-robot-pio/
├── platformio.ini            # Konfigurasi board esp32dev, Arduino framework, 115200 baud
├── .gitignore                # Mengabaikan folder build .pio/ & cache IDE
├── README.md                 # Dokumentasi proyek Kelompok 17
├── include/
│   ├── config.h              # Pinout exact ESP32-DevKitC 38-Pin & parameter default PID
│   ├── imu_mpu6500.h         # Driver I2C MPU6500 (DLPF 20 Hz, Kalman 1D, Complementary, Auto-Recovery)
│   ├── motor_l298n.h         # Driver L298N PWM 16 kHz (Core v2/v3, deadzone, trim, invert)
│   ├── pid_controller.h      # Kontroler PID Closed-Loop (Derivative LPF 15 Hz + Anti-Windup)
│   └── web_dashboard.h       # Dashboard WiFi Chrome offline + Joystick Analog (PROGMEM)
└── src/
    └── main.cpp              # Task Dual-Core FreeRTOS, REST API JSON, & penyimpanan Flash NVS
```

---

## 🚀 Cara Build & Upload (VS Code + PlatformIO)

1. Pastikan ekstensi **PlatformIO IDE** sudah terpasang di **VS Code**.
2. Clone repository ini lalu buka foldernya di VS Code (**File → Open Folder...**).
3. **Matikan saklar baterai `SW1`** pada robot, lalu hubungkan kabel Micro-USB ke ESP32-DevKitC.
4. Klik **`✓` (Build)** di bottom bar VS Code → lalu klik **`→` (Upload)**.
   - *(Jika stuck di `Connecting...`, tahan tombol **`BOOT`** di ESP32 sampai progres upload berjalan.)*
5. Lepas kabel USB, pegang robot tegak di lantai, lalu nyalakan saklar baterai **`SW1`** (tahan diam ±1,5 detik saat booting untuk kalibrasi gyro).

---

## 🎮 Cara Pengoperasian & Tuning Cepat

1. Hubungkan WiFi Laptop/HP *(matikan data seluler 4G/5G jika memakai HP)* ke:
   - **SSID:** `BalanceBot-Kelompok17`
   - **Password:** `12345678`
2. Buka browser Chrome → akses **`http://192.168.4.1`**.
3. Pastikan **`MPU6500 OK`** dan **`250 Hz`** tampil hijau.
4. Pegang robot di titik seimbang paling ringan → klik **🎯 Set Titik Nol** → klik **▶ AKTIFKAN BALANCING (ARM)**.
5. Atur slider **`Kp`, `Ki`, `Kd`, `Deadzone`** sesuai respons lantai, lalu klik **💾 Simpan Permanen** agar tersimpan di Flash ESP32.
6. Geser **Joystick Analog** atau tahan **`W / A / S / D`** untuk bermanuver; tekan **`SPASI`** kapan saja untuk **Stop Darurat**.
