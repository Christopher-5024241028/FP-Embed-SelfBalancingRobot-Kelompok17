#pragma once
#include <Arduino.h>
#include "config.h"

// ============================================================================
// DRIVER MOTOR L298N (KOMPATIBEL ESP32 ARDUINO CORE v2.x DAN v3.x!)
// - Dilengkapi kompensasi Deadzone (minPwm) khas Motor TT Kuning 1:48
// - Dilengkapi Trim Kiri/Kanan & Invert Polaritas langsung dari Web UI
// ============================================================================

class MotorL298N {
public:
  void begin() {
    pinMode(PIN_IN1, OUTPUT);
    pinMode(PIN_IN2, OUTPUT);
    pinMode(PIN_IN3, OUTPUT);
    pinMode(PIN_IN4, OUTPUT);

    digitalWrite(PIN_IN1, LOW);
    digitalWrite(PIN_IN2, LOW);
    digitalWrite(PIN_IN3, LOW);
    digitalWrite(PIN_IN4, LOW);

#if defined(ESP_ARDUINO_VERSION) && (ESP_ARDUINO_VERSION >= ESP_ARDUINO_VERSION_VAL(3, 0, 0))
    // ESP32 Arduino Core 3.x API
    ledcAttach(PIN_ENA, PWM_FREQ_HZ, PWM_RES_BITS);
    ledcAttach(PIN_ENB, PWM_FREQ_HZ, PWM_RES_BITS);
#else
    // ESP32 Arduino Core 2.x API
    ledcSetup(CH_LEFT, PWM_FREQ_HZ, PWM_RES_BITS);
    ledcAttachPin(PIN_ENA, CH_LEFT);
    ledcSetup(CH_RIGHT, PWM_FREQ_HZ, PWM_RES_BITS);
    ledcAttachPin(PIN_ENB, CH_RIGHT);
#endif
    stop();
  }

  void stop() {
    digitalWrite(PIN_IN1, LOW);
    digitalWrite(PIN_IN2, LOW);
    digitalWrite(PIN_IN3, LOW);
    digitalWrite(PIN_IN4, LOW);
    writePwm(PIN_ENA, CH_LEFT, 0);
    writePwm(PIN_ENB, CH_RIGHT, 0);
    lastLeft_  = 0;
    lastRight_ = 0;
  }

  // Menggerakkan kedua motor dengan kompensasi Deadzone & Trim (untuk PID Balancing)
  void driveBalanced(float baseCmd, float turnCmd, const RobotParams& p) {
    float rawL = baseCmd + turnCmd;
    float rawR = (baseCmd - turnCmd) * p.motorTrim;

    int pwmL = applyDeadzone(rawL, p.minPwm, p.maxPwm);
    int pwmR = applyDeadzone(rawR, p.minPwm, p.maxPwm);

    setRaw(pwmL, pwmR, p.invertLeft, p.invertRight);
  }

  // Menggerakkan langsung PWM -255..+255 (untuk Mode Tes Motor di meja!)
  void setRaw(int pwmL, int pwmR, bool invL, bool invR) {
    pwmL = constrain(pwmL, -PWM_MAX, PWM_MAX);
    pwmR = constrain(pwmR, -PWM_MAX, PWM_MAX);
    lastLeft_  = pwmL;
    lastRight_ = pwmR;

    const int outL = invL ? -pwmL : pwmL;
    const int outR = invR ? -pwmR : pwmR;

    applyChannel(PIN_IN1, PIN_IN2, PIN_ENA, CH_LEFT,  outL);
    applyChannel(PIN_IN3, PIN_IN4, PIN_ENB, CH_RIGHT, outR);
  }

  int getLastLeft()  const { return lastLeft_; }
  int getLastRight() const { return lastRight_; }

private:
  static constexpr uint8_t CH_LEFT  = 0;
  static constexpr uint8_t CH_RIGHT = 1;
  int lastLeft_  = 0;
  int lastRight_ = 0;

  static int applyDeadzone(float cmd, int minPwm, int maxPwm) {
    const float a = fabsf(cmd);
    if (a < 2.5f) return 0;  // Zona tenang dekat 0° -> tidak berdengung saat tegak
    const float sign = (cmd >= 0.0f) ? 1.0f : -1.0f;
    // Langsung lewati zona stall L298N secara cepat tapi halus (0.75*minPwm -> minPwm)
    float mag;
    if (a < 8.0f) {
      const float frac = (a - 2.5f) / 5.5f;
      mag = (float)minPwm * (0.75f + 0.25f * frac);
    } else {
      mag = (float)minPwm + (a - 8.0f);
    }
    return (int)(sign * constrain(mag, 0.0f, (float)maxPwm));
  }

  static void applyChannel(uint8_t inA, uint8_t inB, uint8_t pinEn, uint8_t ch, int val) {
    if (val > 0) {
      digitalWrite(inA, HIGH);
      digitalWrite(inB, LOW);
      writePwm(pinEn, ch, val);
    } else if (val < 0) {
      digitalWrite(inA, LOW);
      digitalWrite(inB, HIGH);
      writePwm(pinEn, ch, -val);
    } else {
      digitalWrite(inA, LOW);
      digitalWrite(inB, LOW);
      writePwm(pinEn, ch, 0);
    }
  }

  static void writePwm(uint8_t pin, uint8_t ch, int duty) {
#if defined(ESP_ARDUINO_VERSION) && (ESP_ARDUINO_VERSION >= ESP_ARDUINO_VERSION_VAL(3, 0, 0))
    ledcWrite(pin, duty);
#else
    ledcWrite(ch, duty);
#endif
  }
};
