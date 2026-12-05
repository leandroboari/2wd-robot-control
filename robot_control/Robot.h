#pragma once
#include "Encoder.h"
#include "MotionProfile.h"
#include "Motor.h"
#include "Params.h"
#include "Wheel.h"
#include "config.h"

enum class LogMode : uint8_t {
  Off = 0,
  Position = 1,  // referência e posição das rodas (mm)
  Speed = 2,     // referência e velocidade das rodas (mm/s)
  Pwm = 3,       // PWM aplicado
  Csv = 4,       // tudo, em CSV, para análise em planilha/Python
};

class Robot {
 public:
  Robot();

  void begin();
  void update();  // chamar no loop(); roda o controle no período fixo

  void move(float distanceMm);
  void stop();
  void openLoop(int pwmLeft, int pwmRight);
  void calibrate();
  void zeroEncoders();
  void printStatus();
  bool busy() const { return mode_ != Mode::Idle; }

  Params params;
  LogMode logMode = LogMode::Off;

 private:
  enum class Mode : uint8_t { Idle, Moving, Settling, OpenLoop, Calibrating };

  void runClosedLoop(float dt, bool settling);
  void finishMove(bool timedOut);
  void updateCalibration();
  void finishCalibration();
  void log();

  Motor leftMotor_;
  Motor rightMotor_;
  Encoder leftEncoder_;
  Encoder rightEncoder_;
  Wheel left_;
  Wheel right_;

  MotionProfile profile_;
  Mode mode_ = Mode::Idle;
  int8_t moveDir_ = 1;
  float posRef_ = 0;
  float velRef_ = 0;
  uint32_t lastControlUs_ = 0;
  uint32_t moveStartMs_ = 0;
  uint32_t settleStartMs_ = 0;
  uint32_t lastLogMs_ = 0;

  // Calibração: degraus de PWM em malha aberta
  static constexpr int CAL_STEP = 64;
  static constexpr int CAL_POINTS = PWM_MAX / CAL_STEP + 1;
  static constexpr uint32_t CAL_SETTLE_MS = 700;
  static constexpr uint32_t CAL_MEASURE_MS = 500;
  int calIndex_ = 0;
  uint32_t calStepStartMs_ = 0;
  float calSum_[2] = {0, 0};
  int calSamples_ = 0;
  int calPwm_[CAL_POINTS];
  float calSpeed_[2][CAL_POINTS];

  int calPwmAt(int i) const;
};
