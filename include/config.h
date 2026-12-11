#pragma once
#include <Arduino.h>

// ============================================================================
// KONFIGURASI PIN — ESP32-DevKitC (38-PIN, 19 PIN/SISI)
// 100% Sesuai Peta PCB Dot Matrix 7x9 cm & Skematik Stepdown MP1584EN
// CATATAN: Pin Flash GPIO 6-11 DILARANG dipakai!
// ============================================================================

// Driver Motor L298N (Jumper 5V_EN dilepas, +5V diisi dari MP1584EN!)
constexpr uint8_t PIN_ENA = 32;  // Pin 7 Kiri  — PWM Motor Kiri  (+ R4 10k pull-down)
constexpr uint8_t PIN_IN1 = 33;  // Pin 8 Kiri  — Arah Motor Kiri A
constexpr uint8_t PIN_IN2 = 25;  // Pin 9 Kiri  — Arah Motor Kiri B
constexpr uint8_t PIN_IN3 = 26;  // Pin 10 Kiri — Arah Motor Kanan A
constexpr uint8_t PIN_IN4 = 27;  // Pin 11 Kiri — Arah Motor Kanan B
constexpr uint8_t PIN_ENB = 18;  // Pin 9 Kanan — PWM Motor Kanan (+ R5 10k pull-down)

// Sensor IMU MPU6500 / GY-6500 (I2C 3.3V — JANGAN colok 5V!)
constexpr uint8_t PIN_I2C_SDA = 21;  // Pin 6 Kanan
constexpr uint8_t PIN_I2C_SCL = 22;  // Pin 3 Kanan
constexpr uint32_t I2C_CLOCK_HZ = 100000;  // 100 kHz super stabil utk kabel jumper Lt.1 -> Lt.3!

// Monitor Baterai 2S Li-ion 18650 (Pembagi R1=22k ke +VBAT, R2=10k ke GND)
// Rasio = (22 + 10) / 10 = 3.20 -> pada 8.4V terbaca 2.625V (aman < 3.3V!)
// GPIO 35 ada di ADC1 -> 100% aman dipakai bersamaan dengan WiFi!
constexpr uint8_t PIN_BAT_ADC = 35;  // Pin 6 Kiri
constexpr float BAT_DIVIDER_RATIO = (22.0f + 10.0f) / 10.0f;  // 3.20
constexpr float BAT_WARN_VOLT     = 6.60f;  // Peringatan cas baterai (tanpa BMS!)
constexpr float BAT_CRIT_VOLT     = 6.30f;  // Kritis — motor dimatikan demi keamanan sel

// LED Indikator Onboard ESP32 (Pin 15 Kanan)
constexpr uint8_t PIN_LED = 2;

// ============================================================================
// KONFIGURASI WIFI ACCESS POINT (PENGGANTI OLED & REMOTE)
// Laptop/HP konek WiFi ini -> buka Chrome -> http://192.168.4.1
// ============================================================================
constexpr const char* WIFI_AP_SSID = "BalanceBot-Kelompok17";
constexpr const char* WIFI_AP_PASS = "12345678";

// ============================================================================
// KONFIGURASI REAL-TIME CONTROL LOOP (CORE 1)
// ============================================================================
constexpr uint32_t LOOP_FREQ_HZ   = 250;                  // 250 Hz (4 ms per siklus)
constexpr uint32_t LOOP_PERIOD_US = 1000000 / LOOP_FREQ_HZ;
constexpr float    LOOP_DT_SEC    = 1.0f / LOOP_FREQ_HZ;  // 0.004 s

// PWM L298N + Motor TT Kuning (500 Hz memberi torsi halus di kecepatan rendah tanpa dengung!)
// PWM L298N + Motor TT Kuning: 16 kHz ULTRASONIK -> HILANGKAN SUARA "NGINGGG"!
constexpr uint32_t PWM_FREQ_HZ    = 16000;
constexpr uint8_t  PWM_RES_BITS   = 8;     // 0 .. 255
constexpr int      PWM_MAX        = 255;

// Batas Sudut Jatuh (Auto-Shutoff pengaman motor & gir plastik TT)
constexpr float FALL_ANGLE_DEG    = 42.0f;
constexpr float RECOVER_ANGLE_DEG = 12.0f;

// ============================================================================
// STRUKTUR PARAMETER TUNING (DISIMPAN PERMANEN DI FLASH NVS ESP32)
// ============================================================================
struct RobotParams {
  // PID Balancing (Textbook Stabil utk MPU6500 Lt.1 + L298N 16kHz + Motor TT 1:48)
  float kp = 32.0f;          // Kuat menahan kemiringan (naikkan 25..55 sesuai berat robot)
  float ki = 15.0f;          // Halus utk tahan posisi di tempat (jangan terlalu besar!)
  float kd = 0.60f;          // Peredam goyangan (LPF 15 Hz -> bebas getar!)
  float setpoint = 0.0f;     // Titik seimbang mekanis (derajat)
  float holdGain = 0.0f;     // Dinonaktifkan (murni PID stabil tanpa feedback liar!)

  // Kompensasi Motor TT Kuning + L298N (16 kHz silent)
  int   minPwm = 72;         // Ambang mulai putar roda TT (naikkan jika telat muter)
  int   maxPwm = 245;        // Batas atas PWM
  float motorTrim = 1.00f;   // Penyeimbang kecepatan Kanan/Kiri (0.70 .. 1.30)

  // Remote Control WASD
  float driveTiltDeg = 2.8f; // Sudut miring target saat tekan W/S (derajat)
  float turnSpeed    = 58.0f;// Beda PWM kiri-kanan saat tekan A/D

  // Filter IMU & Orientasi (Bisa dibalik dari Web UI tanpa bongkar kabel!)
  uint8_t filterMode = 0;    // 0 = Kalman 1D (rekomendasi), 1 = Complementary
  float   compAlpha  = 0.98f;// Bobot gyro untuk Complementary Filter
  uint8_t pitchAxis  = 0;    // 0 = Sumbu X (default), 1 = Sumbu Y (jika IMU diputar 90°)
  bool    invertPitch = false;
  bool    invertLeft  = false;
  bool    invertRight = false;

  // Kalibrasi Pembacaan Voltase Baterai 2S
  float batCalFactor = 1.00f;
};

// ============================================================================
// STATUS REAL-TIME ROBOT (DIBAGIKAN CORE 1 -> CORE 0 WEB DASHBOARD)
// ============================================================================
enum RobotMode : uint8_t {
  MODE_STANDBY = 0,  // Motor mati (siap di-ARM)
  MODE_ARMED   = 1,  // Aktif Menyeimbangkan (PID ON)
  MODE_FALLEN  = 2,  // Jatuh (> 42 deg), motor otomatis mati
  MODE_ESTOP   = 3,  // Stop Darurat (SPASI / Tombol Merah)
  MODE_TEST    = 4,  // Mode Tes Motor Kiri/Kanan di meja
  MODE_LOWBAT  = 5   // Baterai kritis (< 6.30 V)
};

struct RobotTelemetry {
  float pitchDeg      = 0.0f;
  float gyroRateDps   = 0.0f;
  float accAngleDeg   = 0.0f;
  float targetPitch   = 0.0f;
  float pidOutput     = 0.0f;
  float pTerm         = 0.0f;
  float iTerm         = 0.0f;
  float dTerm         = 0.0f;
  int   pwmLeft       = 0;
  int   pwmRight      = 0;
  float batteryVolt   = 0.0f;
  bool  batteryWarn   = false;
  bool  imuOk         = false;
  uint8_t imuWhoAmI   = 0;
  float axG           = 0.0f;  // Raw Accel X/Y/Z (dalam satuan g) untuk diagnostik orientasi!
  float ayG           = 0.0f;
  float azG           = 0.0f;
  float loopHz        = 0.0f;
  RobotMode mode      = MODE_STANDBY;
};

// Perintah Remote WASD & Tes Motor (Core 0 -> Core 1)
struct RemoteCommand {
  float throttle      = 0.0f;  // -1.0 (Mundur S) .. +1.0 (Maju W)
  float steering      = 0.0f;  // -1.0 (Kiri A)   .. +1.0 (Kanan D)
  uint32_t lastCmdMs  = 0;     // Failsafe: otomatis 0 jika > 450 ms tidak ada sinyal

  int testPwmLeft     = 0;
  int testPwmRight    = 0;
  uint32_t testUntilMs = 0;
};
