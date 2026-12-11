/*
 * ============================================================================
 *  TEST 2: PENGUJIAN ARAH & DEADZONE PWM MOTOR TT KUNING + DRIVER L298N
 *  Kelompok 17 — Lab B401 Teknik Komputer ITS
 * ============================================================================
 *  Fungsi:
 *   1. Menguji arah putar Motor Kiri (ENA=32, IN1=33, IN2=25) & Kanan (ENB=18, IN3=26, IN4=27)
 *   2. Menyapu PWM dari 40 -> 180 (frekuensi 16 kHz) untuk mencari ambang deadzone (minPwm)
 *   3. Membaca tegangan Baterai 2S di GPIO 35 saat motor berbeban
 *  PERINGATAN: Angkat robot di atas meja saat menjalankan tes ini!
 * ============================================================================
 */

#include <Arduino.h>
#include "config.h"
#include "motor_l298n.h"

MotorL298N motorTest;

void printBat() {
  const float vBat = (analogReadMilliVolts(PIN_BAT_ADC) / 1000.0f) * BAT_DIVIDER_RATIO;
  Serial.printf("  [Baterai 2S: %.2f V]\n", vBat);
}

void setup() {
  Serial.begin(115200);
  delay(400);
  analogReadResolution(12);
  analogSetPinAttenuation(PIN_BAT_ADC, ADC_11db);

  motorTest.begin();
  Serial.println("\n=== [TEST MOTOR] Uji Arah & Deadzone PWM L298N (16 kHz) ===");
  printBat();
}

void loop() {
  Serial.println("\n1) Motor KIRI Maju (PWM 140)...");
  motorTest.setRaw(140, 0, false, false);
  delay(1200);
  motorTest.stop();
  delay(500);

  Serial.println("2) Motor KIRI Mundur (PWM -140)...");
  motorTest.setRaw(-140, 0, false, false);
  delay(1200);
  motorTest.stop();
  delay(500);

  Serial.println("3) Motor KANAN Maju (PWM 140)...");
  motorTest.setRaw(0, 140, false, false);
  delay(1200);
  motorTest.stop();
  delay(500);

  Serial.println("4) Motor KANAN Mundur (PWM -140)...");
  motorTest.setRaw(0, -140, false, false);
  delay(1200);
  motorTest.stop();
  delay(800);

  Serial.println("5) Sweep Deadzone PWM (40 -> 160) kedua roda Maju:");
  for (int pwm = 40; pwm <= 160; pwm += 15) {
    Serial.printf("   PWM = %d", pwm);
    printBat();
    motorTest.setRaw(pwm, pwm, false, false);
    delay(700);
  }
  motorTest.stop();
  Serial.println("=== Siklus tes selesai. Berhenti 4 detik... ===");
  delay(4000);
}
