#include "Wheel.h"
#include "config.h"

Wheel::Wheel(int index, Motor& motor, Encoder& encoder)
    : index_(index), motor_(motor), encoder_(encoder) {}

void Wheel::begin() {
  motor_.begin();
  encoder_.begin();
}

void Wheel::reset() {
  encoder_.reset();
  pid_.reset();
  pos_ = 0;
  vel_ = 0;
  velCmd_ = 0;
}

void Wheel::readSensors() {
  pos_ = encoder_.distanceMm();
  vel_ += SPEED_FILTER_ALPHA * (encoder_.speedMmS() - vel_);
}

void Wheel::control(float posRef, float velRef, float velCorrection, int8_t moveDir,
                    const Params& p, float dt) {
  encoder_.setDirection(moveDir);

  float vCmd = velRef + p.kPos * (posRef - pos_) + velCorrection;
  if (vCmd * moveDir < 0) vCmd = 0;  // nunca inverte no meio do deslocamento
  velCmd_ = vCmd;

  if (fabsf(vCmd) < 1.0f) {
    pid_.reset();
    motor_.brake();
    return;
  }

  float ff = moveDir * (p.deadzone[index_] + p.kff[index_] * fabsf(vCmd));
  pid_.setGains(p.kp, p.ki, p.kd);
  if (moveDir > 0) {
    pid_.setOutputLimits(0, PWM_MAX);
  } else {
    pid_.setOutputLimits(-PWM_MAX, 0);
  }

  int out = lroundf(pid_.update(vCmd - vel_, dt, ff));
  if (out == 0) {
    motor_.brake();
  } else {
    motor_.setPwm(out);
  }
}

void Wheel::openLoop(int pwm) {
  velCmd_ = 0;
  if (pwm != 0) encoder_.setDirection(pwm > 0 ? 1 : -1);
  motor_.setPwm(pwm);
}

void Wheel::brake() {
  velCmd_ = 0;
  pid_.reset();
  motor_.brake();
}
