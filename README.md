#  FP-Embed-SelfBalancingRobot-Kelompok17

Laporan Lengkap & Repository Final Project **Praktikum Sistem Tertanam 2026/2027** — **Lab B401, Departemen Teknik Komputer ITS**.

Robot penyeimbang dua roda (*Two-Wheeled Self-Balancing Robot*) berbasis **ESP32-DevKitC (38-Pin)** dengan arsitektur **Dual-Core FreeRTOS**, **1D Kalman Filter + Closed-Loop PID (`250 Hz`)**, **PWM Ultrasonik `16 kHz`** (senyap), sasis **3D Print Custom 3-Level Full M3**, serta **Dashboard WiFi & Joystick Analog 100% Offline** (`http://192.168.4.1`) sebagai pengganti OLED dan remote nirkabel.

---

## Ringkasan Kelengkapan 6 Luaran Final Project

| No | Luaran Wajib (Lab B401) | Bukti di Repository | Status |
| :---: | :--- | :--- | :---: |
| 1 | **Prototipe Self-Balancing Robot yang berfungsi** | [Foto Robot](assets/foto_robot_kelompok17.jpg) & [Video Demo](assets/demo_self_balancing_kelompok17.mp4) | ✅ Lengkap |
| 2 | **Source code sistem tertanam** | [`src/main.cpp`](src/main.cpp), [`include/`](include/), [`test/`](test/), [`platformio.ini`](platformio.ini) | ✅ Lengkap |
| 3 | **Diagram blok arsitektur sistem** | Bagian [Blok Diagram Sistem](#1-blok-diagram-sistem) (Mermaid) | ✅ Lengkap |
| 4 | **Diagram interkoneksi perangkat keras** | [Skematik Stepdown 2S HD](assets/skematik_stepdown_2s.svg) & [Tabel Pinout](#-daftar-pinout-final-esp32-devkitc-38-pin) | ✅ Lengkap |
| 5 | **Hasil pengujian dan evaluasi performa** | Bagian [Hasil Pengujian & Evaluasi Performa](#-hasil-pengujian--evaluasi-performa) | ✅ Lengkap |
| 6 | **Demonstrasi fungsional sistem** | Bagian [Demonstrasi Fungsional Sistem](#-demonstrasi-fungsional-sistem) ([`assets/demo_self_balancing_kelompok17.mp4`](assets/demo_self_balancing_kelompok17.mp4)) | ✅ Lengkap |

---

## Identitas Kelompok 17

| Nama | NRP | Peran |
| :--- | :--- | :--- |
| *Christopher Joenathan Hindarto* | *5024241028* | Desain Sasis 3D, Mekanik & Perakitan |
| *Kenny Gabriel Manurung* | *5024241022* | Wiring PCB 7×9 cm, Power & Kalibrasi |
| *Bagas Aryo Dananjoyo* | *5024241031* | Firmware Dual-Core ESP32, PID & Web Dashboard |

---

---

## Dokumentasi Robot & Sasis 3D Print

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

## 📊 Hasil Pengujian & Evaluasi Performa

### 1. Tabel Hasil Pengujian Subsistem

| Subsistem yang Diuji | Metode Pengujian | Hasil Terukur | Status |
| :--- | :--- | :--- | :---: |
| **Sistem Daya & Proteksi** | Pengukuran multimeter `MP1584EN` + `D1 1N4002` & pembacaan ADC `GPIO 35` (`22k/10k`) | Output `MP1584EN` stabil `+5,65 V` → ESP32 `5V0` `~4,95 V`; baterai 2S terbaca real-time `7,90–7,94 V` tanpa *brownout* saat start motor | ✅ Lulus |
| **Sensor IMU `MPU6500`** | Uji `test_imu_calibration.cpp` (`I2C 100 kHz`, DLPF `20 Hz`, Kalman 1D) | `WHO_AM_I = 0x70` terdeteksi stabil; sudut datar konsisten di sekitar `0,0°` dengan auto-koreksi orientasi & bebas *drift* | ✅ Lulus |
| **Aktuator `L298N` + Motor TT** | Uji `test_motor_pwm.cpp` (`1 kHz` vs `16 kHz` ultrasonik) & sweep deadzone | Pergantian ke **PWM `16 kHz`** menghilangkan suara dengung (*whine*) motor; kompensasi *deadzone* membuat respons miring kecil cepat & halus | ✅ Lulus |
| **Real-Time Dual-Core FreeRTOS** | Monitoring frekuensi loop Core 1 saat dashboard WiFi & Joystick aktif di Core 0 | Loop kontrol tetap stabil deterministik di **`250 Hz` (`4 ms`)** tanpa *stutter* meski HTTP telemetri berjalan di `~12 Hz` | ✅ Lulus |
| **Keseimbangan & Remote WiFi** | Uji berdiri mandiri di lantai keramik & kontrol Joystick / WASD (`192.168.4.1`) | Robot mampu **berdiri seimbang mandiri** pada lantai licin, merespons perintah maju/mundur/belok, serta auto-stop saat `|pitch| > 42°` | ✅ Lulus |

### 2. Evaluasi Kendala & Solusi Rekayasa yang Diterapkan

1. **Penempatan Fisik IMU (`Level 3` vs `Level 1`):**
   - *Temuan:* Saat `MPU6500` diletakkan di puncak Level 3 (`~18 cm` dari poros), percepatan linear saat roda mengoreksi kemiringan mengacaukan akselerometer.
   - *Solusi:* Memindahkan `MPU6500` ke dudukan khusus tengah poros **Level 1** dengan *Foam Tape 3M* (peredam getaran) dan menyesuaikan `Kalman rMeasure = 0.035` → pembacaan sudut jauh lebih presisi dan responsif.
2. **Jitter & Suara Dengung Motor TT (`L298N`):**
   - *Temuan:* PWM `1 kHz` menimbulkan bunyi dengung nyaring dan *step deadzone* keras memicu getaran balik ke gyro.
   - *Solusi:* Menaikkan PWM ke **ultrasonik `16 kHz`**, menambah DLPF hardware `20 Hz` pada `MPU6500` + Low-Pass Filter `15 Hz` pada suku Derivative PID, serta meredam EMI motor dengan kapasitor `C5/C6 100 nF`.
3. **Stabilitas Keseimbangan Murni (Pure PID):**
   - *Temuan:* Umpan balik *effort* tanpa encoder berpotensi menimbulkan *positive feedback*.
   - *Solusi:* Menggunakan **Pure Closed-Loop PID** (*Derivative-on-Measurement* + *Anti-Windup*) dengan kalibrasi *Setpoint* presisi satu klik dan penyimpanan permanen di Flash NVS ESP32.

---

##  Demonstrasi Fungsional Sistem

Video pengujian robot berdiri & menyeimbangkan diri secara mandiri (*full battery power*, tanpa kabel USB, kontrol nirkabel aktif):

- 🎬 **[[Tonton / Unduh Video Demo Self-Balancing Kelompok 17](https://drive.google.com/file/d/1QzPaOd5tH2UBluGU7tsrA-sC_Uxv3utS/view?usp=sharing)]**

---

##  Struktur Direktori Repository

```text
FP-Embed-SelfBalancingRobot-Kelompok17/
├── src/
│   └── main.cpp                             # Kode utama Dual-Core FreeRTOS (Core 1 PID 250Hz + Core 0 WiFi/API/NVS)
├── include/
│   ├── config.h                             # Konfigurasi pin ESP32-DevKitC 38-Pin & parameter default PID
│   ├── imu_mpu6500.h                        # Driver bare-metal I2C MPU6500 + Kalman 1D + Complementary Filter
│   ├── motor_l298n.h                        # Driver L298N PWM 16 kHz + deadzone + trim + invert polaritas
│   ├── pid_controller.h                     # Kontroler PID Closed-Loop (LPF 15 Hz + Anti-Windup)
│   └── web_dashboard.h                      # Dashboard Chrome offline + Joystick Analog (PROGMEM)
├── test/
│   ├── test_imu_calibration.cpp             # Pengujian terpisah: scan I2C, cek offset IMU, & output Serial Plotter
│   └── test_motor_pwm.cpp                   # Pengujian terpisah: cek arah putar & sweep deadzone PWM motor L298N
├── assets/
│   ├── demo_self_balancing_kelompok17.mp4   # Video demonstrasi fungsional robot berdiri mandiri (3,7 MB)
│   ├── skematik_stepdown_2s.svg             # Skematik rangkaian lengkap (zero-crossing HD)
│   ├── foto_robot_kelompok17.jpg            # Foto robot terakit (3 Level Full M3)
│   ├── hasil_3dprint_sasis.jpg              # Foto hasil cetak 3D print sasis presisi
│   ├── dashboard_wifi_telemetry.jpg         # Screenshot telemetri & dashboard WiFi
│   └── stl/                                 # 5 file STL sasis 3D print (watertight, support-free)
├── platformio.ini                           # Konfigurasi PlatformIO (esp32dev, Arduino framework, 115200 baud)
├── .gitignore
└── README.md                                # Laporan lengkap proyek (halaman utama)
```

---

## Cara Build, Upload, & Pengoperasian (VS Code + PlatformIO)

1. Buka folder repository di **VS Code** (dengan ekstensi **PlatformIO IDE**).
2. Matikan saklar baterai `SW1`, colok Micro-USB ke ESP32-DevKitC, lalu klik **`✓` (Build)** → **`→` (Upload)**.
3. Cabut USB, pegang robot tegak di lantai, lalu nyalakan saklar `SW1` (tahan diam ±1,5 detik saat kalibrasi gyro).
4. Hubungkan WiFi Laptop/HP *(matikan 4G/5G bila memakai HP)* ke:
   - **SSID:** `BalanceBot-Kelompok17` · **Password:** `12345678`
   - Buka Chrome → **`http://192.168.4.1`**
5. Pegang robot di titik seimbang → klik **🎯 Set Titik Nol** → klik **▶ AKTIFKAN BALANCING (ARM)** → kendalikan lewat **Joystick Analog** atau **`W / A / S / D`** (`SPASI` untuk Stop Darurat).
