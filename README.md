# 🤖 FP-Embed-SelfBalancingRobot-Kelompok17

Laporan Lengkap & Repository Final Project **Praktikum Sistem Tertanam 2026/2027** — **Lab B401, Departemen Teknik Komputer ITS**.

Robot penyeimbang dua roda (*Two-Wheeled Self-Balancing Robot*) berbasis **ESP32-DevKitC (38-Pin)** dengan arsitektur **Dual-Core FreeRTOS**, **1D Kalman Filter + Closed-Loop PID (`250 Hz`)**, **PWM Ultrasonik `16 kHz`** (senyap), sasis **3D Print Custom 3-Level Full M3**, serta **Dashboard WiFi & Joystick Analog 100% Offline** (`http://192.168.4.1`) sebagai pengganti OLED dan remote nirkabel.

---

## 👥 Identitas Kelompok 17

| Nama | NRP | Peran |
| :--- | :--- | :--- |
| *(Isi Nama Anggota 1)* | *(NRP)* | Desain Sasis 3D, Mekanik & Perakitan |
| *(Isi Nama Anggota 2)* | *(NRP)* | Wiring PCB 7×9 cm, Power & Kalibrasi |
| *(Isi Nama Anggota 3)* | *(NRP)* | Firmware Dual-Core ESP32, PID & Web Dashboard |

---

## 📸 Dokumentasi Robot & Sasis 3D Print

| Robot Terakit (3 Level Full M3) | Hasil 3D Print Sasis Presisi | Dashboard WiFi & Telemetri Live |
| :---: | :---: | :---: |
| ![Foto Robot Kelompok 17](assets/foto_robot_kelompok17.jpg) | ![Hasil 3D Print Sasis](assets/hasil_3dprint_sasis.jpg) | ![Dashboard WiFi Telemetri](assets/dashboard_wifi_telemetry.jpg) |

---

## 📐 Spesifikasi Fisik & Kepatuhan Batas Lab B401

| Parameter | Spesifikasi Kelompok 17 | Batas Lab B401 | Status |
| :--- | :--- | :--- | :---: |
| **Lebar Total (Roda–Roda)** | `19,0 cm` | `≤ 20,0 cm` | ✅ Lolos |
| **Tinggi Total (ke ESP32)** | `20,1 cm` | `≤ 30,0 cm` | ✅ Lolos |
| **Kedalaman Sasis** | `9,6 cm` | — | ✅ Ringkas |
| **Penggerak** | `2× Motor TT Kuning 1:48 Dual-Shaft` + `2× Roda 65 mm` | 2 roda diferensial | ✅ Lolos |
| **Sumber Daya** | Full Baterai `2× 18650 (2S, 7,4–8,4 V)` di atas trek | Full battery power | ✅ Lolos |
| **Kontrol Nirkabel** | WiFi AP **`BalanceBot-Kelompok17`** (Joystick & WASD) | Wajib wireless remote | ✅ Lolos |

---

## 🏗️ Blok Diagram & Skematik Rangkaian

### 1. Blok Diagram Sistem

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

### 2. Skematik Wiring Lengkap (`Stepdown MP1584EN + L298N + ESP32 38-Pin`)

![Skematik Rangkaian Stepdown 2S](assets/skematik_stepdown_2s.svg)

---

## 🔌 Daftar Pinout Final (`ESP32-DevKitC 38-Pin`)

> **Catatan:** Seluruh pin Flash internal (`GPIO 6–11`) dihindari, dan monitor baterai memakai `GPIO 35` (`ADC1`) sehingga 100% aman berjalan bersamaan dengan WiFi.

| Fungsi | Pin ESP32 | Posisi di DevKitC 38-Pin | Keterangan Hardware |
| :--- | :--- | :--- | :--- |
| **Motor Kiri (L298N A)** | `ENA = 32`, `IN1 = 33`, `IN2 = 25` | Pin 7, 8, 9 Kiri | `ENA` + resistor pull-down `R4 10 kΩ` |
| **Motor Kanan (L298N B)** | `IN3 = 26`, `IN4 = 27`, `ENB = 18` | Pin 10–11 Kiri, Pin 9 Kanan | `ENB` + resistor pull-down `R5 10 kΩ` |
| **IMU MPU6500 (I2C)** | `SDA = 21`, `SCL = 22`, `3V3` | Pin 6 & 3 Kanan, Pin 1 Kiri | Wajib `3,3 V` + decoupling `C4 100 nF` |
| **Monitor Baterai 2S** | `ADC = 35` (`ADC1_CH7`) | Pin 6 Kiri | `R1 = 22 kΩ` (+VBAT), `R2 = 10 kΩ` (GND), maks `2,63 V` |
| **Daya Logika ESP32** | `5V0` & `GND` | Pin 19 & 14 Kiri, Pin 1 & 7 Kanan | Dari `MP1584EN` (`+5,65 V`) via `D1 (1N4002)` + `Elco C3 470 µF` |
| **LED Status Onboard** | `GPIO 2` | Pin 15 Kanan | Nyala terus = `ARMED`, kedip pelan = `STANDBY`, kedip cepat = `WARNING` |

**Komponen Proteksi & Anti-Noise:**
- **Dioda `D1 (1N4002)`:** Mencegah arus balik dari stepdown ke port USB laptop saat debugging.
- **Elco `C1 (1000 µF/25V)` & `C3 (470 µF/16V)`:** Meredam lonjakan arus start motor agar ESP32 bebas *brownout/reset*.
- **Keramik `C5 & C6 (100 nF)`:** Disolder menyilang langsung di kaki tembaga kedua Motor TT Kuning (+ lem tembak) untuk meredam EMI *brushed DC* agar I2C MPU6500 tidak hang.

---

## 🧠 Arsitektur Firmware (Dual-Core FreeRTOS) & Pengujian

Firmware dibangun **tanpa library eksternal** (murni `esp32` Arduino Core: `Wire.h`, `WiFi.h`, `WebServer.h`, `Preferences.h`) dan otomatis kompatibel dengan **ESP32 Core v2.x & v3.x**:

- **Core 1 — Real-Time Control Task (`250 Hz` / `4 ms` deterministik via `vTaskDelayUntil`):**
  - **Driver I2C `MPU6500` (`include/imu_mpu6500.h`):** `100 kHz`, Hardware DLPF `20 Hz`, auto-detect `WHO_AM_I` & posisi terbalik `flipZ_`, serta *Auto-Recovery I2C* & *Auto-Reconnect*.
  - **Sensor Fusion:** **1D Kalman Filter** & **Complementary Filter** (switchable live).
  - **Closed-Loop PID (`include/pid_controller.h`):** *Derivative-on-Measurement* dengan Low-Pass Filter `15 Hz` + *Anti-Windup Integral Clamping*.
  - **Driver L298N (`include/motor_l298n.h`):** **PWM Ultrasonik `16 kHz`** (menghilangkan suara `nging`), kompensasi *deadzone*, trim kiri/kanan, dan invert polaritas.
  - **Proteksi Keamanan:** *Fall-Detection* (`|pitch| > 42°`), alarm baterai rendah (`≤ 6,60 V`), cut-off baterai kritis (`≤ 6,30 V`), dan *failsafe* remote `450 ms`.
- **Core 0 — WiFi AP, Dashboard Chrome & Flash NVS:**
  - Terisolasi penuh dari Core 1 melalui *thread-safe spinlock* (`portMUX_TYPE`).
  - Menyajikan Dashboard 100% offline (`http://192.168.4.1`) dengan **Joystick Analog (HP/Mouse)**, **WASD + SPASI**, grafik osiloskop live, live PID tuning + **Simpan Permanen ke Flash NVS (`Preferences`)**, serta diagnostik raw `Ax/Ay/Az` & tes motor.

---

## 📁 Struktur Direktori Repository

```text
FP-Embed-SelfBalancingRobot-Kelompok17/
├── src/
│   └── main.cpp                     # Kode utama Dual-Core FreeRTOS (Core 1 PID 250Hz + Core 0 WiFi/API/NVS)
├── include/
│   ├── config.h                     # Konfigurasi pin ESP32-DevKitC 38-Pin & parameter default PID
│   ├── imu_mpu6500.h                # Driver bare-metal I2C MPU6500 + Kalman 1D + Complementary Filter
│   ├── motor_l298n.h                # Driver L298N PWM 16 kHz + deadzone + trim + invert polaritas
│   ├── pid_controller.h             # Kontroler PID Closed-Loop (LPF 15 Hz + Anti-Windup)
│   └── web_dashboard.h              # Dashboard Chrome offline + Joystick Analog (PROGMEM)
├── test/
│   ├── test_imu_calibration.cpp     # Pengujian terpisah: scan I2C, cek offset IMU, & output Serial Plotter
│   └── test_motor_pwm.cpp           # Pengujian terpisah: cek arah putar & sweep deadzone PWM motor L298N
├── assets/
│   ├── skematik_stepdown_2s.svg     # Skematik rangkaian lengkap (zero-crossing HD)
│   ├── foto_robot_kelompok17.jpg    # Foto robot terakit (3 Level Full M3)
│   ├── hasil_3dprint_sasis.jpg      # Foto hasil cetak 3D print sasis presisi
│   ├── dashboard_wifi_telemetry.jpg # Screenshot telemetri & dashboard WiFi
│   └── stl/                         # 5 file STL sasis 3D print (watertight, support-free)
├── platformio.ini                   # Konfigurasi PlatformIO (esp32dev, Arduino framework, 115200 baud)
├── .gitignore
└── README.md                        # Laporan lengkap proyek (halaman utama)
```

---

## 🚀 Cara Build, Upload, & Pengoperasian (VS Code + PlatformIO)

1. Buka folder repository di **VS Code** (dengan ekstensi **PlatformIO IDE**).
2. Matikan saklar baterai `SW1`, colok Micro-USB ke ESP32-DevKitC, lalu klik **`✓` (Build)** → **`→` (Upload)**.
3. Cabut USB, pegang robot tegak di lantai, lalu nyalakan saklar `SW1` (tahan diam ±1,5 detik saat kalibrasi gyro).
4. Hubungkan WiFi Laptop/HP *(matikan 4G/5G bila memakai HP)* ke:
   - **SSID:** `BalanceBot-Kelompok17` · **Password:** `12345678`
   - Buka Chrome → **`http://192.168.4.1`**
5. Pegang robot di titik seimbang → klik **🎯 Set Titik Nol** → klik **▶ AKTIFKAN BALANCING (ARM)** → kendalikan lewat **Joystick Analog** atau **`W / A / S / D`** (`SPASI` untuk Stop Darurat).
