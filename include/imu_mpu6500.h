#pragma once
#include <Arduino.h>
#include <Wire.h>
#include "config.h"

// ============================================================================
// DRIVER IMU MPU6500 (GY-6500) + KALMAN 1D & COMPLEMENTARY FILTER
// - Tanpa library eksternal -> 0 risiko error kompilasi!
// - Mendukung MPU6500 (0x70), MPU9250 (0x71), dan MPU6050 (0x68)
// - Hardware DLPF 41 Hz aktif untuk meredam getaran gearbox Motor TT Kuning!
// - Dilengkapi Auto-Recovery I2C bila terjadi gangguan EMI motor
// ============================================================================

class Kalman1D {
public:
  // Parameter noise yang optimal untuk MPU6500 di robot self-balancing
  float qAngle   = 0.001f;  // Process noise variance untuk sudut
  float qBias    = 0.003f;  // Process noise variance untuk bias gyro
  float rMeasure = 0.035f;  // Optimal & responsif untuk MPU6500 di tengah poros Level 1!

  void reset(float initialAngle) {
    angle_ = initialAngle;
    bias_  = 0.0f;
    p00_ = 0.0f; p01_ = 0.0f;
    p10_ = 0.0f; p11_ = 0.0f;
  }

  float update(float newAngleDeg, float newRateDps, float dt) {
    // 1. Prediksi (State Prediction) dari Gyro
    rate_   = newRateDps - bias_;
    angle_ += dt * rate_;

    // Prediksi Matriks Kovariansi Error P
    p00_ += dt * (dt * p11_ - p01_ - p10_ + qAngle);
    p01_ -= dt * p11_;
    p10_ -= dt * p11_;
    p11_ += qBias * dt;

    // 2. Koreksi (Measurement Update) dari Akselerometer
    const float y = newAngleDeg - angle_;          // Inovasi / error sudut
    const float s = p00_ + rMeasure;               // Kovariansi inovasi
    const float k0 = p00_ / s;                     // Kalman Gain sudut
    const float k1 = p10_ / s;                     // Kalman Gain bias

    angle_ += k0 * y;
    bias_  += k1 * y;

    // Update Matriks Kovariansi Error P
    const float p00Temp = p00_;
    const float p01Temp = p01_;
    p00_ -= k0 * p00Temp;
    p01_ -= k0 * p01Temp;
    p10_ -= k1 * p00Temp;
    p11_ -= k1 * p01Temp;

    return angle_;
  }

  float getRate() const { return rate_; }

private:
  float angle_ = 0.0f;
  float bias_  = 0.0f;
  float rate_  = 0.0f;
  float p00_ = 0.0f, p01_ = 0.0f, p10_ = 0.0f, p11_ = 0.0f;
};

class ImuMPU6500 {
public:
  bool begin() {
    delay(120);  // Tunggu MPU6500 selesai power-on reset
    Wire.begin(PIN_I2C_SDA, PIN_I2C_SCL);
    Wire.setClock(I2C_CLOCK_HZ);
    Wire.setTimeOut(10);  // Timeout singkat 10 ms agar tidak pernah menghambat sistem!

    // Auto-deteksi alamat 0x68 (AD0=GND) atau 0x69 (AD0=VCC) dengan ping ACK dulu
    addr_ = 0x68;
    bool ack = pingAddr(0x68);
    if (!ack) {
      addr_ = 0x69;
      ack = pingAddr(0x69);
    }

    if (!ack) {
      // Coba scan cepat seluruh bus I2C (0x08..0x77) untuk diagnostik di Serial & Dashboard!
      whoAmI_ = 0x00;
      for (uint8_t a = 0x08; a <= 0x77; a++) {
        if (pingAddr(a)) {
          whoAmI_ = a;  // Simpan alamat yang merespons untuk ditampilkan di UI
          break;
        }
      }
      ok_ = false;
      return false;
    }

    // Baca WHO_AM_I (0x75): 0x70=MPU6500, 0x71=MPU9250, 0x68=MPU6050, atau clone lain!
    whoAmI_ = readReg(0x75);
    // Terima selama alamat 0x68/0x69 ACK dan WHO_AM_I bukan bus kosong (0x00/0xFF)
    ok_ = (whoAmI_ != 0x00 && whoAmI_ != 0xFF);
    if (!ok_) return false;

    // Reset & Bangunkan MPU6500 (Clock source: Auto PLL)
    writeReg(0x6B, 0x80);  // Device reset
    delay(80);
    writeReg(0x6B, 0x01);  // Wake up, Auto PLL clock
    delay(30);

    // Konfigurasi Filter Hardware (DLPF ~20 Hz -> meredam getaran gir plastik motor TT!)
    writeReg(0x1A, 0x04);  // CONFIG: DLPF_CFG = 4 (Gyro BW 20 Hz)
    writeReg(0x1D, 0x04);  // ACCEL_CONFIG2 (MPU6500): A_DLPFCFG = 4 (Accel BW 21 Hz)

    // Sample Rate Divider: 1 kHz / (1 + 3) = 250 Hz (sinkron tepat dengan loop PID!)
    writeReg(0x19, 0x03);

    // Skala Gyro: ±500 deg/s (65.5 LSB per deg/s) -> presisi tinggi & tidak saturasi saat jatuh
    writeReg(0x1B, 0x08);
    // Skala Accel: ±4g (8192 LSB per g) -> tahan hentakan roda tanpa clipping
    writeReg(0x1C, 0x08);

    delay(30);
    return true;
  }

  // Kalibrasi offset gyro & sudut awal (Robot harus diam ±1 detik!)
  // Otomatis mendeteksi apakah modul MPU6500 dipasang terbalik (chip menghadap bawah, Az < 0)!
  bool calibrate(const RobotParams& p, int samples = 300) {
    if (!ok_) return false;
    float sumGx = 0.0f, sumGy = 0.0f, sumAz = 0.0f;
    int valid = 0;

    // Pass 1: cek arah sumbu Z (atas vs terbalik) & bias gyro
    for (int i = 0; i < samples; i++) {
      int16_t ax, ay, az, gx, gy, gz;
      if (readRaw(ax, ay, az, gx, gy, gz)) {
        sumGx += gx / 65.5f;
        sumGy += gy / 65.5f;
        sumAz += (float)az;
        valid++;
      }
      delay(3);
    }
    if (valid < 50) return false;

    gyroBiasX_ = sumGx / valid;
    gyroBiasY_ = sumGy / valid;
    // Hanya anggap modul terbalik (chip hadap bawah) jika Az benar-benar mendekati -1g (< -0.65g),
    // supaya saat boot dalam keadaan robot tergeletak miring TIDAK salah mendeteksi flipZ_!
    const float avgAzG = (sumAz / valid) / 8192.0f;
    if (avgAzG < -0.65f) flipZ_ = true;
    else if (avgAzG > 0.65f) flipZ_ = false;

    // Hitung sudut awal sesudah flipZ_ ditetapkan (dijamin dekat 0°, bukan ±180°!)
    float sumAccAngle = 0.0f;
    int valid2 = 0;
    for (int i = 0; i < 40; i++) {
      int16_t ax, ay, az, gx, gy, gz;
      if (readRaw(ax, ay, az, gx, gy, gz)) {
        sumAccAngle += computeAccPitch(ax, ay, az, p);
        valid2++;
      }
      delay(2);
    }
    const float initAngle = (valid2 > 0) ? (sumAccAngle / valid2) : 0.0f;

    kalman_.reset(initAngle);
    compAngle_ = initAngle;
    pitchDeg_  = initAngle;
    return true;
  }

  // Dipanggil setiap 4 ms (250 Hz) di Core 1
  bool update(float dt, const RobotParams& p) {
    int16_t ax, ay, az, gx, gy, gz;
    if (!readRaw(ax, ay, az, gx, gy, gz)) {
      errCount_++;
      // Auto-recovery I2C bila gagal berturut-turut (anti-hang EMI motor!)
      if (errCount_ >= 10) {
        recoverI2C();
        errCount_ = 0;
      }
      return false;
    }
    errCount_ = 0;

    accAngleDeg_ = computeAccPitch(ax, ay, az, p);
    axG_ = ax / 8192.0f;
    ayG_ = ay / 8192.0f;
    azG_ = az / 8192.0f;

    // Jika user ganti sumbu (X<->Y) atau balik pitch di Web UI, langsung reset Kalman ke sudut baru!
    if (p.pitchAxis != lastAxis_ || p.invertPitch != lastInv_) {
      lastAxis_ = p.pitchAxis;
      lastInv_  = p.invertPitch;
      kalman_.reset(accAngleDeg_);
      compAngle_ = accAngleDeg_;
    }

    // Pilih sumbu gyro sesuai orientasi pemasangan fisik MPU6500
    float rawRate = (p.pitchAxis == 0)
                      ? ((gx / 65.5f) - gyroBiasX_)
                      : ((gy / 65.5f) - gyroBiasY_);
    if (p.invertPitch) rawRate = -rawRate;
    gyroRateDps_ = rawRate;

    // Jalankan kedua filter agar transisi saat ganti mode di Web UI mulus
    const float kAngle = kalman_.update(accAngleDeg_, gyroRateDps_, dt);
    compAngle_ = p.compAlpha * (compAngle_ + gyroRateDps_ * dt) + (1.0f - p.compAlpha) * accAngleDeg_;

    pitchDeg_ = (p.filterMode == 0) ? kAngle : compAngle_;
    return true;
  }

  bool    isOk()        const { return ok_; }
  uint8_t getWhoAmI()   const { return whoAmI_; }
  float   getPitch()    const { return pitchDeg_; }
  float   getGyroRate() const { return gyroRateDps_; }
  float   getAccAngle() const { return accAngleDeg_; }
  float   getAxG()      const { return axG_; }
  float   getAyG()      const { return ayG_; }
  float   getAzG()      const { return azG_; }

private:
  uint8_t  addr_      = 0x68;
  uint8_t  whoAmI_    = 0;
  bool     ok_        = false;
  uint16_t errCount_  = 0;

  float gyroBiasX_    = 0.0f;
  float gyroBiasY_    = 0.0f;
  bool  flipZ_        = false;
  uint8_t lastAxis_   = 255;
  bool    lastInv_    = false;
  float axG_          = 0.0f;
  float ayG_          = 0.0f;
  float azG_          = 0.0f;
  float pitchDeg_     = 0.0f;
  float gyroRateDps_  = 0.0f;
  float accAngleDeg_  = 0.0f;
  float compAngle_    = 0.0f;
  Kalman1D kalman_;

  float computeAccPitch(int16_t ax, int16_t ay, int16_t az, const RobotParams& p) const {
    // Jika modul terbalik (flipZ_ = true, Az < 0), balik tanda (ay, az) agar nol tetap di 0° (bukan ±180°!)
    const float fz = flipZ_ ? (float)(-az) : (float)az;
    const float fy = flipZ_ ? (float)(-ay) : (float)ay;
    const float fx = flipZ_ ? (float)(ax)  : (float)(-ax);
    float deg = (p.pitchAxis == 0)
                  ? atan2f(fy, fz) * RAD_TO_DEG
                  : atan2f(fx, fz) * RAD_TO_DEG;
    return p.invertPitch ? -deg : deg;
  }

  bool pingAddr(uint8_t a) {
    Wire.beginTransmission(a);
    return (Wire.endTransmission(true) == 0);
  }

  void writeReg(uint8_t reg, uint8_t val) {
    Wire.beginTransmission(addr_);
    Wire.write(reg);
    Wire.write(val);
    Wire.endTransmission(true);
  }

  uint8_t readReg(uint8_t reg) {
    Wire.beginTransmission(addr_);
    Wire.write(reg);
    if (Wire.endTransmission(true) != 0) return 0xFF;
    if (Wire.requestFrom(addr_, (uint8_t)1, (uint8_t)true) != 1) return 0xFF;
    return Wire.read();
  }

  bool readRaw(int16_t& ax, int16_t& ay, int16_t& az, int16_t& gx, int16_t& gy, int16_t& gz) {
    Wire.beginTransmission(addr_);
    Wire.write(0x3B);  // ACCEL_XOUT_H (14 byte berurutan: Accel 6B + Temp 2B + Gyro 6B)
    if (Wire.endTransmission(true) != 0) return false;
    if (Wire.requestFrom(addr_, (uint8_t)14, (uint8_t)true) != 14) return false;

    // PENTING: urutan baca byte harus eksplisit (evaluasi "a | b" di C++ tidak terjamin berurutan!)
    auto rd16 = []() -> int16_t {
      const uint8_t hi = Wire.read();
      const uint8_t lo = Wire.read();
      return (int16_t)((hi << 8) | lo);
    };
    ax = rd16();
    ay = rd16();
    az = rd16();
    rd16();  // Lewati temperatur
    gx = rd16();
    gy = rd16();
    gz = rd16();
    return true;
  }

  void recoverI2C() {
    Wire.end();
    pinMode(PIN_I2C_SCL, OUTPUT);
    for (int i = 0; i < 9; i++) {
      digitalWrite(PIN_I2C_SCL, HIGH);
      delayMicroseconds(5);
      digitalWrite(PIN_I2C_SCL, LOW);
      delayMicroseconds(5);
    }
    Wire.begin(PIN_I2C_SDA, PIN_I2C_SCL);
    Wire.setClock(I2C_CLOCK_HZ);
    Wire.setTimeOut(15);
  }
};
