#include "MotionProfile.h"
#include <math.h>

static constexpr float PI_F = 3.14159265f;

const char* profileShapeName(ProfileShape shape) {
  switch (shape) {
    case ProfileShape::Step:      return "degrau";
    case ProfileShape::Trapezoid: return "trapezio";
    case ProfileShape::SCurve:    return "curva-s";
  }
  return "?";
}

void MotionProfile::plan(float distance, float vMax, float accel, ProfileShape shape) {
  shape_ = shape;
  dir_ = distance < 0 ? -1.0f : 1.0f;
  dist_ = fabsf(distance);
  vPeak_ = vMax;

  if (dist_ <= 0 || vMax <= 0 || accel <= 0) {
    vPeak_ = tAcc_ = dAcc_ = tCruise_ = tTotal_ = 0;
    return;
  }

  switch (shape_) {
    case ProfileShape::Step:
      tAcc_ = 0;
      dAcc_ = 0;
      break;

    case ProfileShape::Trapezoid:
      // v = a·t  ->  tAcc = v/a ; dAcc = v·tAcc/2
      tAcc_ = vPeak_ / accel;
      dAcc_ = 0.5f * vPeak_ * tAcc_;
      if (2 * dAcc_ > dist_) {  // triângulo
        vPeak_ = sqrtf(accel * dist_);
        tAcc_ = vPeak_ / accel;
        dAcc_ = 0.5f * dist_;
      }
      break;

    case ProfileShape::SCurve:
      // v(t) = vPeak·(1 - cos(π·t/tAcc))/2, aceleração de pico = π·vPeak/(2·tAcc)
      // Para a aceleração de pico valer "accel": tAcc = π·vPeak/(2·accel)
      tAcc_ = PI_F * vPeak_ / (2 * accel);
      dAcc_ = 0.5f * vPeak_ * tAcc_;
      if (2 * dAcc_ > dist_) {  // "sino" sem trecho de cruzeiro
        vPeak_ = sqrtf(2 * accel * dist_ / PI_F);
        tAcc_ = PI_F * vPeak_ / (2 * accel);
        dAcc_ = 0.5f * dist_;
      }
      break;
  }

  tCruise_ = (dist_ - 2 * dAcc_) / vPeak_;
  tTotal_ = 2 * tAcc_ + tCruise_;
}

void MotionProfile::ramp(float t, float& pos, float& vel) const {
  if (shape_ == ProfileShape::SCurve) {
    float w = PI_F / tAcc_;
    vel = 0.5f * vPeak_ * (1 - cosf(w * t));
    pos = 0.5f * vPeak_ * (t - sinf(w * t) / w);
  } else {
    float a = vPeak_ / tAcc_;
    vel = a * t;
    pos = 0.5f * a * t * t;
  }
}

void MotionProfile::sample(float t, float& pos, float& vel) const {
  if (t <= 0 || tTotal_ <= 0) {
    pos = 0;
    vel = 0;
  } else if (t < tAcc_) {
    ramp(t, pos, vel);
  } else if (t < tAcc_ + tCruise_) {
    pos = dAcc_ + vPeak_ * (t - tAcc_);
    vel = vPeak_;
  } else if (t < tTotal_) {
    // A desaceleração é o espelho da aceleração.
    float p, v;
    ramp(tTotal_ - t, p, v);
    pos = dist_ - p;
    vel = v;
  } else {
    pos = dist_;
    vel = 0;
  }
  pos *= dir_;
  vel *= dir_;
}
