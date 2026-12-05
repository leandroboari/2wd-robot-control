#include "Pid.h"

void Pid::setGains(float kp, float ki, float kd) {
  kp_ = kp;
  ki_ = ki;
  kd_ = kd;
}

void Pid::setOutputLimits(float minOut, float maxOut) {
  minOut_ = minOut;
  maxOut_ = maxOut;
}

void Pid::reset() {
  integral_ = 0;
  prevError_ = 0;
  first_ = true;
}

float Pid::update(float error, float dt, float feedforward) {
  if (dt <= 0) dt = 1e-3f;

  float derivative = first_ ? 0.0f : (error - prevError_) / dt;
  prevError_ = error;
  first_ = false;

  float newIntegral = integral_ + error * dt;
  float out = feedforward + kp_ * error + ki_ * newIntegral + kd_ * derivative;

  if (out > maxOut_) {
    out = maxOut_;
    if (error < 0) integral_ = newIntegral;  // só integra se ajudar a sair da saturação
  } else if (out < minOut_) {
    out = minOut_;
    if (error > 0) integral_ = newIntegral;
  } else {
    integral_ = newIntegral;
  }
  return out;
}
