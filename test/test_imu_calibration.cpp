/*
 * ============================================================================
 *  TEST 1: KALIBRASI & CEK OFFSET IMU MPU6500 (GY-6500) + SERIAL PLOTTER
 *  Kelompok 17 — Lab B401 Teknik Komputer ITS
 * ============================================================================
 *  Fungsi:
 *   1. Scan bus I2C (SDA=21, SCL=22, 100 kHz) & cek register WHO_AM_I (0x75)
 *   2. Hitung rata-rata offset Gyro (Gx, Gy, Gz) & Accel (Ax, Ay, Az) dari 500 sampel
 *   3. Output format Serial Plotter (115200 baud): AccAngle,KalmanPitch,GyroRate
 * ============================================================================
 */

#include <Arduino.h>
#include <Wire.h>
#include "config.h"
#include "imu_mpu6500.h"

ImuMPU6500 imuTest;
RobotParams testParams;

void setup() {
  Serial.begin(115200);
  delay(400);
  Serial.println("\n=== [TEST IMU] Kalibrasi & Offset MPU6500 (Kelompok 17) ===");

  if (!imuTest.begin()) {
    Serial.printf("GAGAL: MPU6500 tidak merespons (I2C scan: 0x%02X)\n", imuTest.getWhoAmI());
    Serial.println("Cek kabel: 3V3, GND, SDA(GPIO21), SCL(GPIO22), & NCS.");
    while (true) delay(500);
  }

  Serial.printf("OK: MPU6500 terdeteksi! WHO_AM_I = 0x%02X\n", imuTest.getWhoAmI());
  Serial.println("Tahan robot TEGAK & DIAM selama 1.5 detik untuk kalibrasi...");
  imuTest.calibrate(testParams, 500);
  Serial.println("Kalibrasi selesai! Format Serial Plotter: AccAngle,KalmanPitch,GyroRate");
}

void loop() {
  static uint32_t lastUs = micros();
  const uint32_t nowUs = micros();
  const float dt = (nowUs - lastUs) * 1e-6f;
  lastUs = nowUs;

  if (imuTest.update(dt, testParams)) {
    Serial.printf("Acc:%.2f,Kalman:%.2f,Gyro:%.2f,Az:%.2f\n",
                  imuTest.getAccAngle(),
                  imuTest.getPitch(),
                  imuTest.getGyroRate(),
                  imuTest.getAzG());
  }
  delay(20);  // ~50 Hz agar grafik Serial Plotter mudah dibaca
}
