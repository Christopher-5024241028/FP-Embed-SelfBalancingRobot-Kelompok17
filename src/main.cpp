/*
 * ============================================================================
 *  TWO-WHEELED SELF-BALANCING ROBOT — FINAL PROJECT PRAKTIKUM SISTEM TERTANAM
 *  Lab B401 Teknik Komputer ITS (2026/2027)
 * ============================================================================
 *  Hardware Stack (100% Sesuai PCB Dot Matrix 7x9 cm & Sasis 3 Level M3 v2.1):
 *   - MCU       : ESP32-DevKitC (38-Pin, 19 Pin/Sisi)
 *   - IMU       : MPU6500 / GY-6500 (I2C SDA=21, SCL=22, 3.3V)
 *   - Driver    : L298N (ENA=32, IN1=33, IN2=25, IN3=26, IN4=27, ENB=18)
 *   - Motor     : 2x Yellow TT Gearbox 1:48 Dual-Shaft + 2x Roda 65 mm (+ C5/C6)
 *   - Power     : 2x 18650 (2S) -> SW1 -> L298N + MP1584EN (+5.65V via 1N4002)
 *   - Monitor   : Pembagi R1=22k / R2=10k -> GPIO 35 (ADC1, aman dengan WiFi)
 *   - UI/Remote : Laptop Chrome WiFi AP "BalanceBot-B401" -> http://192.168.4.1
 *
 *  Arsitektur Dual-Core FreeRTOS:
 *   - CORE 1 (Prioritas Tinggi, 250 Hz / 4 ms deterministik):
 *       Baca MPU6500 -> Kalman/Complementary Filter -> PID Closed-Loop -> L298N
 *   - CORE 0 (Non-Blocking):
 *       WiFi Access Point + Web Server Dashboard + Live PID Tuning + NVS Flash
 *
 *  Zero External Library Dependencies:
 *   Cukup instal Board "esp32 by Espressif Systems" di Arduino IDE!
 * ============================================================================
 */

#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <Preferences.h>

#include "config.h"
#include "imu_mpu6500.h"
#include "motor_l298n.h"
#include "pid_controller.h"
#include "web_dashboard.h"

// ============================================================================
// OBJEK GLOBAL & SINKRONISASI ANTAR CORE (THREAD-SAFE SPINLOCK)
// ============================================================================
ImuMPU6500  imu;
MotorL298N  motors;
BalancePID  pid;
WebServer   server(80);
Preferences prefs;

portMUX_TYPE gMux = portMUX_INITIALIZER_UNLOCKED;

RobotParams    gParams;
RobotTelemetry gTele;
RemoteCommand  gCmd;

volatile bool gCalibRequested = false;
volatile RobotMode gRequestedMode = MODE_STANDBY;

// ============================================================================
// PENYIMPANAN PERMANEN DI FLASH NVS ESP32 (PREFERENCES)
// ============================================================================
void loadParamsFromFlash() {
  if (!prefs.begin("sbr_k17_v4", true)) return;  // Preset stabil v4 (16kHz silent + pure PID!)
  gParams.kp           = prefs.getFloat("kp",   gParams.kp);
  gParams.ki           = prefs.getFloat("ki",   gParams.ki);
  gParams.kd           = prefs.getFloat("kd",   gParams.kd);
  gParams.setpoint     = prefs.getFloat("sp",   gParams.setpoint);
  gParams.holdGain     = prefs.getFloat("hg",   gParams.holdGain);
  gParams.minPwm       = prefs.getInt("min",    gParams.minPwm);
  gParams.motorTrim    = prefs.getFloat("trim", gParams.motorTrim);
  gParams.driveTiltDeg = prefs.getFloat("dt",   gParams.driveTiltDeg);
  gParams.turnSpeed    = prefs.getFloat("ts",   gParams.turnSpeed);
  gParams.filterMode   = prefs.getUChar("fm",   gParams.filterMode);
  gParams.pitchAxis    = prefs.getUChar("ax",   gParams.pitchAxis);
  gParams.invertPitch  = prefs.getBool("invP",  gParams.invertPitch);
  gParams.invertLeft   = prefs.getBool("invL",  gParams.invertLeft);
  gParams.invertRight  = prefs.getBool("invR",  gParams.invertRight);
  gParams.batCalFactor = prefs.getFloat("bcal", gParams.batCalFactor);
  prefs.end();
}

void saveParamsToFlash(const RobotParams& p) {
  prefs.begin("sbr_k17_v4", false);  // read-write
  prefs.putFloat("kp",   p.kp);
  prefs.putFloat("ki",   p.ki);
  prefs.putFloat("kd",   p.kd);
  prefs.putFloat("sp",   p.setpoint);
  prefs.putFloat("hg",   p.holdGain);
  prefs.putInt("min",    p.minPwm);
  prefs.putFloat("trim", p.motorTrim);
  prefs.putFloat("dt",   p.driveTiltDeg);
  prefs.putFloat("ts",   p.turnSpeed);
  prefs.putUChar("fm",   p.filterMode);
  prefs.putUChar("ax",   p.pitchAxis);
  prefs.putBool("invP",  p.invertPitch);
  prefs.putBool("invL",  p.invertLeft);
  prefs.putBool("invR",  p.invertRight);
  prefs.putFloat("bcal", p.batCalFactor);
  prefs.end();
}

// ============================================================================
// PEMBACAAN VOLTASE BATERAI 2S (GPIO 35, R1=22k / R2=10k, EMA FILTER)
// ============================================================================
float readBatteryVoltage(float calFactor) {
  // analogReadMilliVolts menggunakan kalibrasi pabrik eFuse ESP32 -> jauh lebih akurat!
  const uint32_t mv = analogReadMilliVolts(PIN_BAT_ADC);
  return (mv / 1000.0f) * BAT_DIVIDER_RATIO * calFactor;
}

// ============================================================================
// CORE 1 TASK: REAL-TIME 250 Hz BALANCING CONTROL LOOP (4 ms DETERMINISTIK!)
// ============================================================================
void controlTask(void* /*pvParameters*/) {
  // 1. Inisialisasi Motor & IMU di Core 1 (agar I2C selalu dimiliki 1 core!)
  motors.begin();
  const bool imuReady = imu.begin();

  RobotParams localP;
  portENTER_CRITICAL(&gMux);
  localP = gParams;
  gTele.imuOk     = imuReady;
  gTele.imuWhoAmI = imu.getWhoAmI();
  portEXIT_CRITICAL(&gMux);

  if (imuReady) {
    Serial.printf("[CORE 1] MPU6500 OK! WHO_AM_I = 0x%02X. Kalibrasi gyro...\n", imu.getWhoAmI());
    imu.calibrate(localP, 300);
    Serial.println("[CORE 1] Kalibrasi selesai! Robot siap di mode STANDBY.");
  } else {
    Serial.println("[CORE 1] ERROR: MPU6500 tidak ditemukan! Cek 3V3/GND/SDA(21)/SCL(22).");
  }

  float batEma = readBatteryVoltage(localP.batCalFactor);
  float smoothThrottle = 0.0f;
  float smoothSteering = 0.0f;
  uint32_t lastMicros  = micros();
  uint32_t batTick     = 0;
  uint32_t ledTick     = 0;
  TickType_t xLastWake = xTaskGetTickCount();
  const TickType_t xPeriodTicks = pdMS_TO_TICKS(4);  // 4 ms = 250 Hz

  for (;;) {
    // Cek permintaan kalibrasi gyro dari tombol Web UI
    if (gCalibRequested) {
      motors.stop();
      pid.reset();
      portENTER_CRITICAL(&gMux);
      localP = gParams;
      gCalibRequested = false;
      portEXIT_CRITICAL(&gMux);

      if (imu.isOk()) imu.calibrate(localP, 300);
      lastMicros = micros();
      xLastWake  = xTaskGetTickCount();
      continue;
    }

    // Ambil snapshot parameter & perintah remote secara aman (tanpa memblokir WiFi)
    RemoteCommand localCmd;
    RobotMode reqMode;
    portENTER_CRITICAL(&gMux);
    localP   = gParams;
    localCmd = gCmd;
    reqMode  = gRequestedMode;
    portEXIT_CRITICAL(&gMux);

    // Hitung dt aktual untuk presisi integrasi Kalman & PID
    const uint32_t nowUs = micros();
    float dt = (nowUs - lastMicros) * 1e-6f;
    lastMicros = nowUs;
    if (dt < 0.001f || dt > 0.05f) dt = LOOP_DT_SEC;
    const float loopHz = 1.0f / dt;

    // Update Sensor IMU + Kalman / Complementary Filter (Auto-Retry tiap 2 detik jika sempat lepas!)
    static uint32_t lastImuRetryMs = 0;
    if (imu.isOk()) {
      imu.update(dt, localP);
    } else if (millis() - lastImuRetryMs >= 2000) {
      lastImuRetryMs = millis();
      if (imu.begin()) {
        Serial.printf("[CORE 1] MPU6500 tersambung kembali! ID=0x%02X\n", imu.getWhoAmI());
        imu.calibrate(localP, 150);
      }
    }
    const float pitch    = imu.getPitch();
    const float gyroRate = imu.getGyroRate();

    // Update Monitor Baterai 2S setiap 25 siklus (~10 Hz) agar sangat halus
    if (++batTick >= 25) {
      batTick = 0;
      const float vRaw = readBatteryVoltage(localP.batCalFactor);
      batEma = (batEma < 0.5f) ? vRaw : (0.90f * batEma + 0.10f * vRaw);
    }
    // Hanya aktifkan proteksi low-bat bila memang tersambung ke baterai (> 2.5V, bukan USB-only!)
    const bool onBattery   = (batEma > 2.5f);
    const bool batWarn     = onBattery && (batEma <= BAT_WARN_VOLT);
    const bool batCritical = onBattery && (batEma <= BAT_CRIT_VOLT);

    // Failsafe Remote WASD: jika tidak ada paket > 450 ms -> otomatis diam (0)
    const uint32_t nowMs = millis();
    float rawTh = (nowMs - localCmd.lastCmdMs <= 450) ? localCmd.throttle : 0.0f;
    float rawSt = (nowMs - localCmd.lastCmdMs <= 450) ? localCmd.steering : 0.0f;

    // Ramping halus perintah WASD agar robot tidak kaget / langsung terjungkal!
    smoothThrottle += (rawTh - smoothThrottle) * 0.12f;
    smoothSteering += (rawSt - smoothSteering) * 0.18f;

    // Tentukan State Machine Robot
    RobotMode curMode = reqMode;
    if (batCritical && curMode == MODE_ARMED) {
      curMode = MODE_LOWBAT;
      portENTER_CRITICAL(&gMux);
      gRequestedMode = MODE_LOWBAT;
      portEXIT_CRITICAL(&gMux);
    }

    // Target Pitch MURNI (Setpoint + Perintah Joystick/WASD — TANPA positive feedback liar!)
    float targetPitch = localP.setpoint + smoothThrottle * localP.driveTiltDeg;
    float pidOut = 0.0f;

    if (curMode == MODE_TEST && nowMs < localCmd.testUntilMs) {
      // Mode Tes Motor di meja (aktif 500 ms saat klik tombol di Dashboard)
      motors.setRaw(localCmd.testPwmLeft, localCmd.testPwmRight, localP.invertLeft, localP.invertRight);
    } else if (curMode == MODE_TEST) {
      motors.stop();
      curMode = MODE_STANDBY;
      portENTER_CRITICAL(&gMux);
      gRequestedMode = MODE_STANDBY;
      portEXIT_CRITICAL(&gMux);
    } else if (curMode == MODE_ARMED && imu.isOk()) {
      // Cek jatuh (> 42 derajat) -> matikan motor demi keamanan gir TT & baterai!
      if (fabsf(pitch - localP.setpoint) > FALL_ANGLE_DEG) {
        motors.stop();
        pid.reset();
        curMode = MODE_FALLEN;
        portENTER_CRITICAL(&gMux);
        gRequestedMode = MODE_FALLEN;
        portEXIT_CRITICAL(&gMux);
      } else {
        pidOut = pid.compute(pitch, gyroRate, targetPitch, dt, localP);
        const float turnPwm = smoothSteering * localP.turnSpeed;
        motors.driveBalanced(pidOut, turnPwm, localP);
      }
    } else {
      motors.stop();
      pid.reset();
    }

    // Pola Kedip LED Onboard (GPIO 2) sebagai indikator cepat tanpa melihat layar
    ledTick++;
    if (!imu.isOk() || batWarn) {
      digitalWrite(PIN_LED, (ledTick / 15) & 1);   // Kedip cepat = Warning Baterai / IMU!
    } else if (curMode == MODE_ARMED) {
      digitalWrite(PIN_LED, HIGH);                 // Nyala terus = ARMED / Balancing aktif!
    } else {
      digitalWrite(PIN_LED, (ledTick / 125) & 1);  // Kedip pelan 1 Hz = Standby aman
    }

    // Kirim telemetri ke Core 0 (Web Dashboard)
    portENTER_CRITICAL(&gMux);
    gTele.pitchDeg    = pitch;
    gTele.gyroRateDps = gyroRate;
    gTele.accAngleDeg = imu.getAccAngle();
    gTele.targetPitch = targetPitch;
    gTele.pidOutput   = pidOut;
    gTele.pTerm       = pid.getP();
    gTele.iTerm       = pid.getI();
    gTele.dTerm       = pid.getD();
    gTele.pwmLeft     = motors.getLastLeft();
    gTele.pwmRight    = motors.getLastRight();
    gTele.batteryVolt = batEma;
    gTele.batteryWarn = batWarn;
    gTele.imuOk       = imu.isOk();
    gTele.imuWhoAmI   = imu.getWhoAmI();
    gTele.axG         = imu.getAxG();
    gTele.ayG         = imu.getAyG();
    gTele.azG         = imu.getAzG();
    gTele.loopHz      = loopHz;
    gTele.mode        = curMode;
    portEXIT_CRITICAL(&gMux);

    // Tunggu tepat hingga siklus 4 ms berikutnya (250 Hz presisi!)
    vTaskDelayUntil(&xLastWake, xPeriodTicks);
  }
}

// ============================================================================
// HANDLER HTTP REST API (CORE 0 — NON-BLOCKING)
// ============================================================================
void setupWebRoutes() {
  // Halaman utama Dashboard Chrome
  server.on("/", HTTP_GET, []() {
    server.send_P(200, "text/html", WEB_DASHBOARD_HTML);
  });

  // JSON Telemetri Live (~12 Hz)
  server.on("/api/telemetry", HTTP_GET, []() {
    RobotTelemetry t;
    portENTER_CRITICAL(&gMux);
    t = gTele;
    portEXIT_CRITICAL(&gMux);

    char buf[310];
    snprintf(buf, sizeof(buf),
      "{\"pitch\":%.2f,\"gyro\":%.1f,\"tgt\":%.2f,\"out\":%.1f,"
      "\"p\":%.1f,\"i\":%.1f,\"d\":%.1f,\"pwmL\":%d,\"pwmR\":%d,"
      "\"bat\":%.2f,\"bWarn\":%d,\"imuOk\":%d,\"who\":%u,\"hz\":%.0f,\"mode\":%u,"
      "\"ax\":%.2f,\"ay\":%.2f,\"az\":%.2f}",
      t.pitchDeg, t.gyroRateDps, t.targetPitch, t.pidOutput,
      t.pTerm, t.iTerm, t.dTerm, t.pwmLeft, t.pwmRight,
      t.batteryVolt, t.batteryWarn ? 1 : 0, t.imuOk ? 1 : 0,
      t.imuWhoAmI, t.loopHz, (unsigned)t.mode,
      t.axG, t.ayG, t.azG);
    server.send(200, "application/json", buf);
  });

  // Baca & Ubah Parameter PID/Motor/IMU secara Live
  server.on("/api/params", HTTP_GET, []() {
    RobotParams p;
    portENTER_CRITICAL(&gMux);
    p = gParams;
    if (server.hasArg("kp"))   p.kp           = constrain(server.arg("kp").toFloat(), 0.0f, 150.0f);
    if (server.hasArg("ki"))   p.ki           = constrain(server.arg("ki").toFloat(), 0.0f, 500.0f);
    if (server.hasArg("kd"))   p.kd           = constrain(server.arg("kd").toFloat(), 0.0f, 15.0f);
    if (server.hasArg("sp"))   p.setpoint     = constrain(server.arg("sp").toFloat(), -20.0f, 20.0f);
    if (server.hasArg("hg"))   p.holdGain     = constrain(server.arg("hg").toFloat(), 0.0f, 0.06f);
    if (server.hasArg("min"))  p.minPwm       = constrain(server.arg("min").toInt(), 0, 160);
    if (server.hasArg("trim")) p.motorTrim    = constrain(server.arg("trim").toFloat(), 0.65f, 1.35f);
    if (server.hasArg("dt"))   p.driveTiltDeg = constrain(server.arg("dt").toFloat(), 0.5f, 10.0f);
    if (server.hasArg("ts"))   p.turnSpeed    = constrain(server.arg("ts").toFloat(), 10.0f, 150.0f);
    if (server.hasArg("bcal")) p.batCalFactor = constrain(server.arg("bcal").toFloat(), 0.80f, 1.20f);
    if (server.hasArg("fm"))   p.filterMode   = (server.arg("fm").toInt() == 1) ? 1 : 0;
    if (server.hasArg("ax"))   p.pitchAxis    = (server.arg("ax").toInt() == 1) ? 1 : 0;
    if (server.hasArg("invP")) p.invertPitch  = (server.arg("invP").toInt() == 1);
    if (server.hasArg("invL")) p.invertLeft   = (server.arg("invL").toInt() == 1);
    if (server.hasArg("invR")) p.invertRight  = (server.arg("invR").toInt() == 1);
    gParams = p;
    portEXIT_CRITICAL(&gMux);

    char buf[280];
    snprintf(buf, sizeof(buf),
      "{\"kp\":%.2f,\"ki\":%.1f,\"kd\":%.2f,\"sp\":%.2f,\"hg\":%.3f,\"min\":%d,\"trim\":%.2f,"
      "\"dt\":%.1f,\"ts\":%.0f,\"bcal\":%.3f,\"fm\":%u,\"ax\":%u,\"invP\":%d,\"invL\":%d,\"invR\":%d}",
      p.kp, p.ki, p.kd, p.setpoint, p.holdGain, p.minPwm, p.motorTrim,
      p.driveTiltDeg, p.turnSpeed, p.batCalFactor,
      (unsigned)p.filterMode, (unsigned)p.pitchAxis,
      p.invertPitch ? 1 : 0, p.invertLeft ? 1 : 0, p.invertRight ? 1 : 0);
    server.send(200, "application/json", buf);
  });

  // Perintah Remote WASD
  server.on("/api/cmd", HTTP_GET, []() {
    const float t = server.hasArg("t") ? constrain(server.arg("t").toFloat(), -1.0f, 1.0f) : 0.0f;
    const float s = server.hasArg("s") ? constrain(server.arg("s").toFloat(), -1.0f, 1.0f) : 0.0f;
    portENTER_CRITICAL(&gMux);
    gCmd.throttle  = t;
    gCmd.steering  = s;
    gCmd.lastCmdMs = millis();
    portEXIT_CRITICAL(&gMux);
    server.send(200, "text/plain", "OK");
  });

  // Ganti Mode: 0=STANDBY, 1=ARMED, 3=E-STOP
  server.on("/api/mode", HTTP_GET, []() {
    const int m = server.hasArg("m") ? server.arg("m").toInt() : 0;
    portENTER_CRITICAL(&gMux);
    if (m == 1)      gRequestedMode = MODE_ARMED;
    else if (m == 3) gRequestedMode = MODE_ESTOP;
    else             gRequestedMode = MODE_STANDBY;
    portEXIT_CRITICAL(&gMux);
    server.send(200, "text/plain", "OK");
  });

  // Ambil sudut sekarang sebagai Titik Nol (Setpoint)
  server.on("/api/zero", HTTP_GET, []() {
    portENTER_CRITICAL(&gMux);
    gParams.setpoint = gTele.pitchDeg;
    portEXIT_CRITICAL(&gMux);
    server.send(200, "text/plain", "OK");
  });

  // Kalibrasi ulang Gyro (1,5 detik diam)
  server.on("/api/calibrate", HTTP_GET, []() {
    portENTER_CRITICAL(&gMux);
    gRequestedMode  = MODE_STANDBY;
    gCalibRequested = true;
    portEXIT_CRITICAL(&gMux);
    server.send(200, "text/plain", "OK");
  });

  // Simpan semua parameter permanen ke Flash NVS
  server.on("/api/save", HTTP_GET, []() {
    RobotParams p;
    portENTER_CRITICAL(&gMux);
    p = gParams;
    portEXIT_CRITICAL(&gMux);
    saveParamsToFlash(p);
    server.send(200, "text/plain", "SAVED");
  });

  // Reset parameter ke nilai default pabrik
  server.on("/api/reset", HTTP_GET, []() {
    RobotParams def;
    portENTER_CRITICAL(&gMux);
    gParams = def;
    portEXIT_CRITICAL(&gMux);
    saveParamsToFlash(def);
    server.send(200, "text/plain", "RESET");
  });

  // Tes Motor Kiri/Kanan di meja selama 500 ms (hanya saat tidak ARMED)
  server.on("/api/testmotor", HTTP_GET, []() {
    const int l = server.hasArg("l") ? constrain(server.arg("l").toInt(), -220, 220) : 0;
    const int r = server.hasArg("r") ? constrain(server.arg("r").toInt(), -220, 220) : 0;
    portENTER_CRITICAL(&gMux);
    if (gRequestedMode != MODE_ARMED) {
      gCmd.testPwmLeft  = l;
      gCmd.testPwmRight = r;
      gCmd.testUntilMs  = millis() + 500;
      gRequestedMode    = MODE_TEST;
    }
    portEXIT_CRITICAL(&gMux);
    server.send(200, "text/plain", "OK");
  });
}

// ============================================================================
// SETUP & LOOP (BERJALAN DI CORE 0 UNTUK WIFI + WEB SERVER)
// ============================================================================
void setup() {
  Serial.begin(115200);
  delay(200);
  Serial.println("\n=== BalanceBot B401 (ESP32-DevKitC 38-Pin) Booting ===");

  pinMode(PIN_LED, OUTPUT);
  digitalWrite(PIN_LED, LOW);

  // Konfigurasi ADC GPIO 35 (0 .. ~3.1V dengan 11 dB attenuation)
  analogReadResolution(12);
  analogSetPinAttenuation(PIN_BAT_ADC, ADC_11db);

  // Muat hasil tuning PID terakhir dari Flash NVS
  loadParamsFromFlash();

  // Jalankan Task Real-Time Balancing 250 Hz di CORE 1 (terpisah penuh dari WiFi!)
  xTaskCreatePinnedToCore(
    controlTask,
    "PID_250Hz",
    4096,
    nullptr,
    2,       // Prioritas lebih tinggi dari task biasa
    nullptr,
    1        // Pin ke CORE 1
  );

  // Jalankan WiFi Access Point di CORE 0
  WiFi.mode(WIFI_AP);
  WiFi.softAP(WIFI_AP_SSID, WIFI_AP_PASS);
  delay(150);

  setupWebRoutes();
  server.begin();

  Serial.printf("[CORE 0] WiFi AP Aktif -> SSID: %s | Pass: %s\n", WIFI_AP_SSID, WIFI_AP_PASS);
  Serial.print("[CORE 0] Buka Chrome di Laptop -> http://");
  Serial.println(WiFi.softAPIP());
}

void loop() {
  server.handleClient();
  delay(2);  // Beri napas Watchdog & WiFi stack di Core 0 (Core 1 tetap 250 Hz murni!)
}
