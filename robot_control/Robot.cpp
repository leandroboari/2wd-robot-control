#include "Robot.h"

Robot::Robot()
    : leftMotor_(PIN_LEFT_IN1, PIN_LEFT_IN2, LEFT_MOTOR_INVERTED),
      rightMotor_(PIN_RIGHT_IN3, PIN_RIGHT_IN4, RIGHT_MOTOR_INVERTED),
      leftEncoder_(PIN_ENCODER_LEFT),
      rightEncoder_(PIN_ENCODER_RIGHT),
      left_(LEFT, leftMotor_, leftEncoder_),
      right_(RIGHT, rightMotor_, rightEncoder_) {
  paramsDefaults(params);
}

void Robot::begin() {
  left_.begin();
  right_.begin();
  left_.brake();
  right_.brake();
  lastControlUs_ = micros();
}

// ---------------------------------------------------------------------------
// Laço de controle
// ---------------------------------------------------------------------------

void Robot::update() {
  uint32_t now = micros();
  if (now - lastControlUs_ < CONTROL_PERIOD_US) return;
  float dt = (now - lastControlUs_) * 1e-6f;
  lastControlUs_ = now;
  if (dt > 0.1f) dt = CONTROL_PERIOD_US * 1e-6f;  // após uma pausa longa

  left_.readSensors();
  right_.readSensors();

  switch (mode_) {
    case Mode::Idle:
    case Mode::OpenLoop:
      break;

    case Mode::Moving: {
      float t = (millis() - moveStartMs_) * 1e-3f;
      profile_.sample(t, posRef_, velRef_);
      runClosedLoop(dt, false);
      if (t >= profile_.duration()) {
        mode_ = Mode::Settling;
        settleStartMs_ = millis();
      }
      break;
    }

    case Mode::Settling: {
      posRef_ = profile_.distance();
      velRef_ = 0;
      float errL = (posRef_ - left_.pos()) * moveDir_;
      float errR = (posRef_ - right_.pos()) * moveDir_;
      bool done = errL <= params.toleranceMm && errR <= params.toleranceMm;
      bool timedOut = millis() - settleStartMs_ > SETTLE_TIMEOUT_MS;
      if (done || timedOut) {
        finishMove(timedOut && !done);
      } else {
        runClosedLoop(dt, true);
      }
      break;
    }

    case Mode::Calibrating:
      updateCalibration();
      break;
  }

  log();
}

void Robot::runClosedLoop(float dt, bool settling) {
  // Sincronismo: se uma roda está à frente da outra, ela desacelera e a outra
  // acelera, mantendo o robô em linha reta.
  float diff = left_.pos() - right_.pos();
  float corrL = -params.kSync * diff;
  float corrR = params.kSync * diff;

  // Na acomodação, cada roda que já chegou fica freada.
  if (settling && (posRef_ - left_.pos()) * moveDir_ <= params.toleranceMm) {
    left_.brake();
  } else {
    left_.control(posRef_, velRef_, corrL, moveDir_, params, dt);
  }
  if (settling && (posRef_ - right_.pos()) * moveDir_ <= params.toleranceMm) {
    right_.brake();
  } else {
    right_.control(posRef_, velRef_, corrR, moveDir_, params, dt);
  }
}

// ---------------------------------------------------------------------------
// Comandos
// ---------------------------------------------------------------------------

void Robot::move(float distanceMm) {
  if (fabsf(distanceMm) <= params.toleranceMm) {
    Serial.println(F("Distancia menor que a tolerancia, nada a fazer."));
    return;
  }

  left_.reset();
  right_.reset();
  moveDir_ = distanceMm > 0 ? 1 : -1;
  profile_.plan(distanceMm, params.vMax, params.accel, params.shape);
  posRef_ = 0;
  velRef_ = 0;
  moveStartMs_ = millis();
  lastLogMs_ = 0;
  mode_ = Mode::Moving;

  if (logMode == LogMode::Off) {
    Serial.printf("Movendo %.1f cm, perfil %s, pico %.1f cm/s, duracao prevista %.2f s\n",
                  distanceMm / 10, profileShapeName(params.shape),
                  profile_.peakSpeed() / 10, profile_.duration());
  } else if (logMode == LogMode::Csv) {
    Serial.println(F("t_ms,ref_mm,esq_mm,dir_mm,vref,vesq,vdir,vcmd_esq,vcmd_dir,pwm_esq,pwm_dir"));
  }
}

void Robot::finishMove(bool timedOut) {
  left_.brake();
  right_.brake();
  mode_ = Mode::Idle;

  float target = profile_.distance();
  float elapsed = (millis() - moveStartMs_) * 1e-3f;
  // A inércia ainda pode avançar um pouco depois do freio: confira com "st".
  Serial.printf("Concluido%s em %.2f s | alvo %.1f cm | esq %.1f cm (erro %+.1f mm) | "
                "dir %.1f cm (erro %+.1f mm)\n",
                timedOut ? " (tempo esgotado)" : "", elapsed, target / 10,
                left_.pos() / 10, left_.pos() - target,
                right_.pos() / 10, right_.pos() - target);
}

void Robot::stop() {
  left_.brake();
  right_.brake();
  if (mode_ != Mode::Idle) Serial.println(F("Parado."));
  mode_ = Mode::Idle;
}

void Robot::openLoop(int pwmLeft, int pwmRight) {
  left_.reset();
  right_.reset();
  left_.openLoop(pwmLeft);
  right_.openLoop(pwmRight);
  posRef_ = 0;
  velRef_ = 0;
  moveStartMs_ = millis();
  lastLogMs_ = 0;
  mode_ = Mode::OpenLoop;
  if (logMode == LogMode::Csv) {
    Serial.println(F("t_ms,ref_mm,esq_mm,dir_mm,vref,vesq,vdir,vcmd_esq,vcmd_dir,pwm_esq,pwm_dir"));
  }
}

void Robot::zeroEncoders() {
  left_.reset();
  right_.reset();
}

void Robot::printStatus() {
  static const char* names[] = {"parado", "movendo", "acomodando", "malha aberta", "calibrando"};
  Serial.printf("Estado: %s\n", names[static_cast<int>(mode_)]);
  Serial.printf("Esquerda: %.1f cm, %.1f cm/s, PWM %d\n", left_.pos() / 10, left_.vel() / 10,
                left_.pwm());
  Serial.printf("Direita:  %.1f cm, %.1f cm/s, PWM %d\n", right_.pos() / 10, right_.vel() / 10,
                right_.pwm());
}

// ---------------------------------------------------------------------------
// Calibração do feedforward (robô suspenso, rodas livres)
//
// Aplica degraus de PWM, mede a velocidade de regime de cada roda e ajusta
// por mínimos quadrados a reta  PWM = zona_morta + kff · velocidade.
// ---------------------------------------------------------------------------

int Robot::calPwmAt(int i) const {
  int pwm = (i + 1) * CAL_STEP;
  return pwm > PWM_MAX ? PWM_MAX : pwm;
}

void Robot::calibrate() {
  left_.reset();
  right_.reset();
  calIndex_ = 0;
  calSamples_ = 0;
  calSum_[LEFT] = calSum_[RIGHT] = 0;
  calStepStartMs_ = millis();
  left_.openLoop(calPwmAt(0));
  right_.openLoop(calPwmAt(0));
  mode_ = Mode::Calibrating;
  Serial.println(F("Calibrando: deixe as rodas livres (robo suspenso). 's' cancela."));
  Serial.println(F("pwm, v_esq (mm/s), v_dir (mm/s)"));
}

void Robot::updateCalibration() {
  uint32_t elapsed = millis() - calStepStartMs_;
  if (elapsed < CAL_SETTLE_MS) return;

  if (elapsed < CAL_SETTLE_MS + CAL_MEASURE_MS) {
    calSum_[LEFT] += left_.vel();
    calSum_[RIGHT] += right_.vel();
    calSamples_++;
    return;
  }

  int n = calSamples_ > 0 ? calSamples_ : 1;
  calPwm_[calIndex_] = calPwmAt(calIndex_);
  calSpeed_[LEFT][calIndex_] = calSum_[LEFT] / n;
  calSpeed_[RIGHT][calIndex_] = calSum_[RIGHT] / n;
  Serial.printf("%d, %.1f, %.1f\n", calPwm_[calIndex_], calSpeed_[LEFT][calIndex_],
                calSpeed_[RIGHT][calIndex_]);

  calIndex_++;
  if (calIndex_ >= CAL_POINTS) {
    finishCalibration();
    return;
  }
  calSamples_ = 0;
  calSum_[LEFT] = calSum_[RIGHT] = 0;
  calStepStartMs_ = millis();
  left_.openLoop(calPwmAt(calIndex_));
  right_.openLoop(calPwmAt(calIndex_));
}

void Robot::finishCalibration() {
  left_.brake();
  right_.brake();
  mode_ = Mode::Idle;

  static const char* names[] = {"esquerda", "direita"};
  const float minSpeed = 20.0f;  // abaixo disso a roda é considerada parada

  for (int w = 0; w < 2; w++) {
    // Regressão linear de PWM em função da velocidade, só com a roda girando.
    float sv = 0, sp = 0, svv = 0, svp = 0;
    int n = 0;
    int firstMoving = -1;
    for (int i = 0; i < CAL_POINTS; i++) {
      float v = calSpeed_[w][i];
      if (v < minSpeed) continue;
      if (firstMoving < 0) firstMoving = calPwm_[i];
      sv += v;
      sp += calPwm_[i];
      svv += v * v;
      svp += v * calPwm_[i];
      n++;
    }
    float den = n * svv - sv * sv;
    if (n < 3 || den <= 0) {
      Serial.printf("Roda %s: dados insuficientes (a roda girou? encoder ligado?)\n", names[w]);
      continue;
    }
    float kff = (n * svp - sv * sp) / den;
    float dz = (sp - kff * sv) / n;
    if (kff <= 0 || dz < 0) {
      Serial.printf("Roda %s: ajuste inconsistente (kff=%.3f dz=%.0f), mantido o anterior\n",
                    names[w], kff, dz);
      continue;
    }
    params.kff[w] = kff;
    params.deadzone[w] = dz;
    Serial.printf("Roda %s: comecou a girar com PWM %d | kff=%.3f dz=%.0f | vel. max ~%.0f mm/s\n",
                  names[w], firstMoving, kff, dz, calSpeed_[w][CAL_POINTS - 1]);
  }
  Serial.println(F("Valores aplicados. Use 'save' para guardar na flash."));
}

// ---------------------------------------------------------------------------
// Telemetria (Serial Plotter da Arduino IDE ou CSV)
// ---------------------------------------------------------------------------

void Robot::log() {
  if (logMode == LogMode::Off) return;
  if (mode_ == Mode::Idle || mode_ == Mode::Calibrating) return;

  uint32_t now = millis();
  if (now - lastLogMs_ < LOG_PERIOD_MS) return;
  lastLogMs_ = now;

  switch (logMode) {
    case LogMode::Position:
      Serial.printf("ref:%.1f,esq:%.1f,dir:%.1f\n", posRef_, left_.pos(), right_.pos());
      break;
    case LogMode::Speed:
      Serial.printf("vref:%.1f,vesq:%.1f,vdir:%.1f\n", velRef_, left_.vel(), right_.vel());
      break;
    case LogMode::Pwm:
      Serial.printf("pwm_esq:%d,pwm_dir:%d\n", left_.pwm(), right_.pwm());
      break;
    case LogMode::Csv:
      Serial.printf("%lu,%.1f,%.1f,%.1f,%.1f,%.1f,%.1f,%.1f,%.1f,%d,%d\n",
                    (unsigned long)(now - moveStartMs_), posRef_, left_.pos(), right_.pos(),
                    velRef_, left_.vel(), right_.vel(), left_.velCmd(), right_.velCmd(),
                    left_.pwm(), right_.pwm());
      break;
    case LogMode::Off:
      break;
  }
}
