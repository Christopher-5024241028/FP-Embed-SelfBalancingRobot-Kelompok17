#pragma once
#include <Arduino.h>
#include "config.h"

// ============================================================================
// KONTROLER PID CLOSED-LOOP UNTUK SELF-BALANCING ROBOT
// - Derivative-on-Measurement (memakai gyroRate langsung -> super halus, nol
//   "derivative kick" saat setpoint berubah karena perintah WASD!)
// - Anti-Windup Integral Clamping (mencegah integral meledak saat tertahan)
// ============================================================================

class BalancePID {
public:
  void reset() {
    integral_ = 0.0f;
    gyroFilt_ = 0.0f;
    pTerm_ = 0.0f;
    iTerm_ = 0.0f;
    dTerm_ = 0.0f;
    output_ = 0.0f;
  }

  float compute(float pitchDeg, float gyroRateDps, float targetDeg, float dt, const RobotParams& p) {
    // Error positif = robot miring ke depan -> motor maju untuk "mengejar" pusat massa
    float error = pitchDeg - targetDeg;

    // Deadband mikro ±0.20° agar motor tidak getar saat robot sudah tegak tenang
    if (fabsf(error) < 0.20f) error = 0.0f;

    // 1. Proportional (P): Gaya dorong utama sebanding dengan sudut miring
    pTerm_ = p.kp * error;

    // 2. Integral (I): Menghilangkan sisa miring statis + Anti-Windup
    integral_ += error * dt;
    const float maxInt = (p.ki > 0.01f) ? (110.0f / p.ki) : 0.0f;
    integral_ = constrain(integral_, -maxInt, maxInt);
    iTerm_ = p.ki * integral_;

    // 3. Derivative (D) dengan Low-Pass Filter (~15 Hz) -> menghilangkan jitter getaran gir TT!
    gyroFilt_ = 0.72f * gyroFilt_ + 0.28f * gyroRateDps;
    dTerm_ = p.kd * gyroFilt_;

    output_ = constrain(pTerm_ + iTerm_ + dTerm_, -(float)p.maxPwm, (float)p.maxPwm);
    return output_;
  }

  float getP()   const { return pTerm_; }
  float getI()   const { return iTerm_; }
  float getD()   const { return dTerm_; }
  float getOut() const { return output_; }

private:
  float integral_ = 0.0f;
  float gyroFilt_ = 0.0f;
  float pTerm_    = 0.0f;
  float iTerm_    = 0.0f;
  float dTerm_    = 0.0f;
  float output_   = 0.0f;
};
