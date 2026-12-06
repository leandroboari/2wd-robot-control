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
      updateItinerary();
      break;

    case Mode::OpenLoop:
      break;

    case Mode::Joystick:
      updateJoystick(dt);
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
      bool done = posRef_ - progress(LEFT) <= params.toleranceMm &&
                  posRef_ - progress(RIGHT) <= params.toleranceMm;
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

// Quanto a roda já avançou no seu próprio sentido de giro (mm, positivo).
float Robot::progress(int w) {
  return wheelDir_[w] * wheel(w).pos();
}

void Robot::runClosedLoop(float dt, bool settling) {
  // Sincronismo: se uma roda avançou mais que a outra, ela desacelera e a
  // outra acelera. Em linha reta, mantém o robô reto; no giro, mantém o
  // centro do giro no lugar.
  float diff = progress(LEFT) - progress(RIGHT);
  float corr[2] = {-params.kSync * diff, params.kSync * diff};

  for (int w = 0; w < 2; w++) {
    Wheel& wh = wheel(w);
    int8_t d = wheelDir_[w];
    // Na acomodação, cada roda que já chegou fica freada.
    if (settling && posRef_ - progress(w) <= params.toleranceMm) {
      wh.brake();
    } else {
      // O perfil é calculado em "avanço" (positivo); cada roda o recebe no
      // seu sentido de giro.
      wh.control(d * posRef_, d * velRef_, d * corr[w], d * profile_.distance(), d, params, dt);
    }
  }
}

// ---------------------------------------------------------------------------
// Comandos
// ---------------------------------------------------------------------------

void Robot::startMotion(float arcMm, int8_t dirLeft, int8_t dirRight) {
  left_.reset();
  right_.reset();
  wheelDir_[LEFT] = dirLeft;
  wheelDir_[RIGHT] = dirRight;
  profile_.plan(arcMm, params.vMax, params.accel, params.shape);
  posRef_ = 0;
  velRef_ = 0;
  moveStartMs_ = millis();
  lastLogMs_ = 0;
  mode_ = Mode::Moving;
  if (logMode == LogMode::Csv) {
    Serial.println(F("t_ms,ref_mm,esq_mm,dir_mm,vref,vesq,vdir,vcmd_esq,vcmd_dir,pwm_esq,pwm_dir"));
  }
}

bool Robot::move(float distanceMm) {
  if (fabsf(distanceMm) <= params.toleranceMm) {
    Serial.println(F("Distancia menor que a tolerancia, nada a fazer."));
    return false;
  }
  int8_t dir = distanceMm > 0 ? 1 : -1;
  motion_ = Motion::Straight;
  startMotion(fabsf(distanceMm), dir, dir);

  if (logMode == LogMode::Off) {
    Serial.printf("Movendo %.1f cm, perfil %s, pico %.1f cm/s, duracao prevista %.2f s\n",
                  distanceMm / 10, profileShapeName(params.shape),
                  profile_.peakSpeed() / 10, profile_.duration());
  }
  return true;
}

bool Robot::turn(float degrees) {
  // Giro no próprio eixo: as rodas giram em sentidos opostos e cada uma
  // percorre um arco de raio igual à metade da distância entre as rodas.
  float arcMm = fabsf(degrees) * DEG_TO_RAD * params.trackMm / 2;
  if (arcMm <= params.toleranceMm) {
    Serial.printf("Angulo pequeno demais: o minimo e cerca de %.0f graus.\n",
                  params.toleranceMm / (params.trackMm / 2) * RAD_TO_DEG);
    return false;
  }
  // Positivo = direita (horário): roda esquerda para frente, direita para trás.
  int8_t dir = degrees > 0 ? 1 : -1;
  motion_ = Motion::Turn;
  turnDeg_ = degrees;
  startMotion(arcMm, dir, -dir);

  if (logMode == LogMode::Off) {
    Serial.printf("Girando %.1f graus para a %s (arco de %.1f cm por roda), pico %.1f cm/s, "
                  "duracao prevista %.2f s\n",
                  fabsf(degrees), degrees > 0 ? "direita" : "esquerda", arcMm / 10,
                  profile_.peakSpeed() / 10, profile_.duration());
  }
  return true;
}

void Robot::finishMove(bool timedOut) {
  left_.brake();
  right_.brake();
  mode_ = Mode::Idle;

  float target = profile_.distance();
  float pl = progress(LEFT);
  float pr = progress(RIGHT);
  float elapsed = (millis() - moveStartMs_) * 1e-3f;
  const char* note = timedOut ? " (tempo esgotado)" : "";

  // A inércia ainda pode avançar um pouco depois do freio: confira com "st".
  if (motion_ == Motion::Turn) {
    // Ângulo estimado pelos encoders: arco médio / raio.
    float angle = (pl + pr) / 2 / (params.trackMm / 2) * RAD_TO_DEG;
    lastResult_ = turnDeg_ > 0 ? angle : -angle;
    Serial.printf("Giro concluido%s em %.2f s | alvo %.1f graus | encoders: %.1f graus | "
                  "esq %.1f cm, dir %.1f cm (alvo %.1f cm)\n",
                  note, elapsed, fabsf(turnDeg_), angle, pl / 10, pr / 10, target / 10);
  } else {
    float sign = wheelDir_[LEFT];
    lastResult_ = sign * (pl + pr) / 2;
    Serial.printf("Concluido%s em %.2f s | alvo %.1f cm | esq %.1f cm (erro %+.1f mm) | "
                  "dir %.1f cm (erro %+.1f mm)\n",
                  note, elapsed, sign * target / 10, sign * pl / 10, pl - target,
                  sign * pr / 10, pr - target);
  }

  if (itinRunning_ && stepIndex_ > 0) {
    stepResult_[stepIndex_ - 1] = lastResult_;
    stepsDone_ = stepIndex_;
    nextStepMs_ = millis() + ITIN_PAUSE_MS;
  }
}

void Robot::stop() {
  left_.brake();
  right_.brake();
  if (mode_ != Mode::Idle || itinRunning_) Serial.println(F("Parado."));
  itinRunning_ = false;
  mode_ = Mode::Idle;
}

void Robot::openLoop(int pwmLeft, int pwmRight) {
  left_.reset();
  right_.reset();
  left_.openLoop(pwmLeft);
  right_.openLoop(pwmRight);
  wheelDir_[LEFT] = wheelDir_[RIGHT] = 1;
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
  static const char* names[] = {"parado",     "movendo",    "acomodando",
                                "malha aberta", "calibrando", "joystick"};
  Serial.printf("Estado: %s\n", names[static_cast<int>(mode_)]);
  Serial.printf("Esquerda: %.1f cm, %.1f cm/s, PWM %d\n", left_.pos() / 10, left_.vel() / 10,
                left_.pwm());
  Serial.printf("Direita:  %.1f cm, %.1f cm/s, PWM %d\n", right_.pos() / 10, right_.vel() / 10,
                right_.pwm());
}

// ---------------------------------------------------------------------------
// Joystick
// ---------------------------------------------------------------------------

bool Robot::joystick(float x, float y, float maxSpeed) {
  if (mode_ != Mode::Idle && mode_ != Mode::Joystick) return false;  // ocupado
  if (itinRunning_) return false;

  joyX_ = constrain(x, -1.0f, 1.0f);
  joyY_ = constrain(y, -1.0f, 1.0f);
  joyMaxSpeed_ = constrain(maxSpeed, 10.0f, JOY_MAX_SPEED_LIMIT);
  uint32_t now = millis();
  if (mode_ == Mode::Joystick && now - lastJoyMs_ > joyMaxGapMs_) joyMaxGapMs_ = now - lastJoyMs_;
  lastJoyMs_ = now;
  joyCount_++;

  if (mode_ != Mode::Joystick) {
    left_.reset();
    right_.reset();
    joyCmd_[LEFT] = joyCmd_[RIGHT] = 0;
    wheelDir_[LEFT] = wheelDir_[RIGHT] = 1;
    mode_ = Mode::Joystick;
    joyCount_ = 1;
    joyMaxGapMs_ = 0;
    joyReportMs_ = now;
    Serial.println(F("Joystick: iniciado."));
  }
  return true;
}

void Robot::updateJoystick(float dt) {
  // Sem comandos recentes (conexão caiu, aba fechada), o alvo vira zero.
  bool fresh = millis() - lastJoyMs_ < JOY_TIMEOUT_MS;
  float x = fresh ? joyX_ : 0;
  float y = fresh ? joyY_ : 0;
  if (sqrtf(x * x + y * y) < JOY_DEADZONE) x = y = 0;

  // De ré, o giro se inverte, como num carro: joystick para trás e para a
  // direita leva a traseira para a direita. A histerese evita que o sentido
  // do giro fique trocando com o joystick perto do meio.
  if (y < -JOY_REVERSE_ON) joyReversing_ = true;
  else if (y > -JOY_REVERSE_OFF) joyReversing_ = false;
  float turn = JOY_TURN_GAIN * x * (joyReversing_ ? -1.0f : 1.0f);

  // Mistura diferencial: y anda, x gira. Normaliza para nenhuma roda passar de 1.
  float target[2] = {y + turn, y - turn};
  float biggest = max(fabsf(target[LEFT]), fabsf(target[RIGHT]));
  if (biggest > 1) {
    target[LEFT] /= biggest;
    target[RIGHT] /= biggest;
  }

  // Rampa de aceleração: a velocidade muda no máximo "accel" por segundo,
  // o que suaviza a partida e a parada também no joystick.
  float maxStep = params.accel * dt;
  for (int w = 0; w < 2; w++) {
    float delta = target[w] * joyMaxSpeed_ - joyCmd_[w];
    joyCmd_[w] += constrain(delta, -maxStep, maxStep);
    wheel(w).controlSpeed(joyCmd_[w], params, dt);
  }

  // Diagnóstico no serial, uma vez por segundo: comandos recebidos, maior
  // intervalo entre eles, alvo, velocidade medida e PWM de cada roda.
  if (millis() - joyReportMs_ >= 1000) {
    Serial.printf("Joystick: %d cmd/s, maior intervalo %lu ms | alvo %.0f/%.0f mm/s | "
                  "vel %.0f/%.0f mm/s | PWM %d/%d\n",
                  joyCount_, (unsigned long)joyMaxGapMs_, joyCmd_[LEFT], joyCmd_[RIGHT],
                  left_.vel(), right_.vel(), left_.pwm(), right_.pwm());
    joyReportMs_ = millis();
    joyCount_ = 0;
    joyMaxGapMs_ = 0;
  }

  if (!fresh && joyCmd_[LEFT] == 0 && joyCmd_[RIGHT] == 0 && left_.stalled() &&
      right_.stalled()) {
    left_.brake();
    right_.brake();
    mode_ = Mode::Idle;
    Serial.printf("Joystick: parado (sem comandos ha %lu ms).\n",
                  (unsigned long)(millis() - lastJoyMs_));
  }
}

// ---------------------------------------------------------------------------
// Itinerário
// ---------------------------------------------------------------------------

int Robot::startItinerary(const String& text) {
  int count = 0;
  int start = 0;
  while (start < (int)text.length() && count <= MAX_STEPS) {
    int end = text.indexOf('\n', start);
    if (end < 0) end = text.length();
    String line = text.substring(start, end);
    line.trim();
    start = end + 1;
    if (line.length() == 0) continue;

    char type = line.charAt(0);
    float value = line.substring(1).toFloat();
    bool valid = (type == 'f' && fabsf(value) <= ITIN_MAX_DISTANCE_MM) ||
                 (type == 'g' && fabsf(value) <= ITIN_MAX_ANGLE_DEG);
    if (!valid || count == MAX_STEPS) return -1;
    steps_[count].type = type;
    steps_[count].value = value;
    stepResult_[count] = 0;
    count++;
  }
  if (count == 0) return -1;

  stop();
  stepCount_ = count;
  stepIndex_ = 0;
  stepsDone_ = 0;
  itinRunning_ = true;
  nextStepMs_ = millis();
  Serial.printf("Itinerario com %d passos.\n", count);
  return count;
}

void Robot::updateItinerary() {
  if (!itinRunning_ || millis() < nextStepMs_) return;

  if (stepIndex_ >= stepCount_) {
    itinRunning_ = false;
    Serial.println(F("Itinerario concluido."));
    return;
  }

  const Step& st = steps_[stepIndex_];
  bool started = st.type == 'f' ? move(st.value) : turn(st.value);
  stepIndex_++;
  if (!started) stepsDone_++;  // pequeno demais para executar: segue
  // A pausa entre passos conta a partir do fim do movimento (finishMove).
  nextStepMs_ = millis();
}

// ---------------------------------------------------------------------------
// Estado para a interface web
// ---------------------------------------------------------------------------

String Robot::statusJson() {
  static const char* modes[] = {"idle", "moving", "settling", "openloop", "cal", "joystick"};
  // Passo em execução (base 0), ou -1. stepIndex_ já aponta para o próximo.
  int current = -1;
  if (itinRunning_ && stepIndex_ > 0 && mode_ != Mode::Idle) current = stepIndex_ - 1;

  String j;
  j.reserve(700);
  j += "{\"mode\":\"";
  j += modes[static_cast<int>(mode_)];
  j += "\",\"itin\":{\"running\":";
  j += itinRunning_ ? "true" : "false";
  j += ",\"current\":";
  j += current;
  j += ",\"done\":";
  j += stepsDone_;
  j += ",\"count\":";
  j += stepCount_;
  j += ",\"results\":[";
  for (int i = 0; i < stepCount_; i++) {
    if (i) j += ',';
    j += String(stepResult_[i], 1);
  }
  j += "]},\"left\":{\"pos\":";
  j += String(left_.pos(), 1);
  j += ",\"vel\":";
  j += String(left_.vel(), 1);
  j += "},\"right\":{\"pos\":";
  j += String(right_.pos(), 1);
  j += ",\"vel\":";
  j += String(right_.vel(), 1);
  j += "},\"vmax\":";
  j += String(params.vMax, 0);
  j += ",\"accel\":";
  j += String(params.accel, 0);
  j += ",\"track\":";
  j += String(params.trackMm, 1);
  j += ",\"wheel\":";
  j += String(WHEEL_DIAMETER_MM, 1);
  j += '}';
  return j;
}

// ---------------------------------------------------------------------------
// Calibração do feedforward (robô suspenso, rodas livres)
// ---------------------------------------------------------------------------

void Robot::calApplyPwm(int pwm) {
  calPwmNow_ = pwm;
  calSamples_ = 0;
  calSum_[LEFT] = calSum_[RIGHT] = 0;
  calStepStartMs_ = millis();
  left_.openLoop(pwm);
  right_.openLoop(pwm);
}

void Robot::calibrate() {
  left_.reset();
  right_.reset();
  calRisingPhase_ = true;
  calStart_[LEFT] = calStart_[RIGHT] = 0;
  calCount_ = 0;
  mode_ = Mode::Calibrating;
  Serial.println(F("Calibrando: deixe as rodas livres (robo suspenso). 's' cancela."));
  Serial.println(F("Fase 1, subida (partida a partir do repouso): pwm, v_esq, v_dir (mm/s)"));
  calApplyPwm(CAL_STEP);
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
  float v[2] = {calSum_[LEFT] / n, calSum_[RIGHT] / n};
  Serial.printf("%d, %.1f, %.1f\n", calPwmNow_, v[LEFT], v[RIGHT]);

  if (calRisingPhase_) {
    for (int w = 0; w < 2; w++) {
      if (calStart_[w] == 0 && v[w] >= CAL_MIN_SPEED) calStart_[w] = calPwmNow_;
    }
    bool bothStarted = calStart_[LEFT] > 0 && calStart_[RIGHT] > 0;
    if (bothStarted || calPwmNow_ >= PWM_MAX) {
      calRisingPhase_ = false;
      Serial.println(F("Fase 2, descida (roda ja girando): pwm, v_esq, v_dir (mm/s)"));
      calApplyPwm(PWM_MAX);
    } else {
      calApplyPwm(min(calPwmNow_ + CAL_STEP, PWM_MAX));
    }
    return;
  }

  if (calCount_ < FF_TABLE_SIZE) {
    calPwm_[calCount_] = calPwmNow_;
    calSpeed_[LEFT][calCount_] = v[LEFT];
    calSpeed_[RIGHT][calCount_] = v[RIGHT];
    calCount_++;
  }

  // O primeiro degrau desce de PWM_MAX (1023) para 992, alinhado ao passo.
  int next = (calPwmNow_ == PWM_MAX ? (PWM_MAX + 1) : calPwmNow_) - CAL_STEP;
  bool bothStopped = v[LEFT] < CAL_MIN_SPEED && v[RIGHT] < CAL_MIN_SPEED;
  if (bothStopped || next < CAL_STEP || calCount_ >= FF_TABLE_SIZE) {
    finishCalibration();
  } else {
    calApplyPwm(next);
  }
}

void Robot::finishCalibration() {
  left_.brake();
  right_.brake();
  mode_ = Mode::Idle;

  static const char* names[] = {"esquerda", "direita"};
  bool anyApplied = false;

  for (int w = 0; w < 2; w++) {
    // Monta a tabela em ordem crescente de velocidade (a descida mediu do
    // PWM maior para o menor). Pontos fora de ordem, por ruído, são ignorados.
    FeedforwardTable t;
    t.n = 0;
    for (int i = calCount_ - 1; i >= 0; i--) {
      float v = calSpeed_[w][i];
      if (v < CAL_MIN_SPEED) continue;
      if (t.n > 0 && v <= t.speed[t.n - 1]) continue;
      t.speed[t.n] = v;
      t.pwm[t.n] = calPwm_[i];
      t.n++;
    }

    if (t.n < 3 || calStart_[w] == 0) {
      Serial.printf("Roda %s: dados insuficientes (a roda girou? encoder ligado?). "
                    "Mantidos os valores anteriores.\n", names[w]);
      continue;
    }

    params.ffTable[w] = t;
    params.startPwm[w] = calStart_[w];
    params.deadzone[w] = t.pwm[0];
    anyApplied = true;
    Serial.printf("Roda %s: parte com PWM %.0f | mantem girando ate PWM %.0f (%.0f mm/s) | "
                  "vel. max %.0f mm/s | %d pontos na tabela\n",
                  names[w], calStart_[w], t.pwm[0], t.speed[0], t.speed[t.n - 1], t.n);
  }

  if (anyApplied) {
    Serial.println(F("Valores aplicados. Use 'save' para guardar na flash e 'ff' para ver as tabelas."));
  }
  float vMaxBoth = 0;
  if (params.ffTable[LEFT].n >= 2 && params.ffTable[RIGHT].n >= 2) {
    vMaxBoth = min(params.ffTable[LEFT].speed[params.ffTable[LEFT].n - 1],
                   params.ffTable[RIGHT].speed[params.ffTable[RIGHT].n - 1]);
  }
  if (vMaxBoth > 0 && params.vMax > 0.8f * vMaxBoth) {
    Serial.printf("Dica: a velocidade maxima (%.0f mm/s) esta perto do limite dos motores "
                  "(%.0f mm/s). Deixe folga para a correcao, por exemplo: v %.0f (cm/s)\n",
                  params.vMax, vMaxBoth, 0.07f * vMaxBoth);
  }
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
      Serial.printf("ref:%.1f,esq:%.1f,dir:%.1f\n", posRef_, progress(LEFT), progress(RIGHT));
      break;
    case LogMode::Speed:
      Serial.printf("vref:%.1f,vesq:%.1f,vdir:%.1f\n", velRef_, wheelDir_[LEFT] * left_.vel(),
                    wheelDir_[RIGHT] * right_.vel());
      break;
    case LogMode::Pwm:
      Serial.printf("pwm_esq:%d,pwm_dir:%d\n", left_.pwm(), right_.pwm());
      break;
    case LogMode::Csv:
      Serial.printf("%lu,%.1f,%.1f,%.1f,%.1f,%.1f,%.1f,%.1f,%.1f,%d,%d\n",
                    (unsigned long)(now - moveStartMs_), posRef_, progress(LEFT), progress(RIGHT),
                    velRef_, wheelDir_[LEFT] * left_.vel(), wheelDir_[RIGHT] * right_.vel(),
                    wheelDir_[LEFT] * left_.velCmd(), wheelDir_[RIGHT] * right_.velCmd(),
                    left_.pwm(), right_.pwm());
      break;
    case LogMode::Off:
      break;
  }
}
