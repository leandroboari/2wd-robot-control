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
  lastTicks_ = 0;
  lastMoveMs_ = millis() - STALL_TIMEOUT_MS - 1;  // começa parada
}

bool Wheel::stalled() const {
  return millis() - lastMoveMs_ > STALL_TIMEOUT_MS;
}

void Wheel::readSensors() {
  long ticks = encoder_.ticks();
  if (ticks != lastTicks_) {
    lastTicks_ = ticks;
    lastMoveMs_ = millis();
  }
  pos_ = ticks * MM_PER_TICK;
  vel_ += SPEED_FILTER_ALPHA * (encoder_.speedMmS() - vel_);
}

void Wheel::control(float posRef, float velRef, float velCorrection, float targetPos,
                    int8_t moveDir, const Params& p, float dt) {
  encoder_.setDirection(moveDir);
  currentDir_ = moveDir;

  // Chegou ao alvo (dentro da tolerância) ou passou dele: freia, em qualquer
  // fase do movimento. Sem isso, se a roda chega antes do fim do perfil, a
  // referência ainda positiva a leva até a contagem seguinte.
  if ((targetPos - pos_) * moveDir <= p.toleranceMm) {
    brake();
    return;
  }

  float vCmd = velRef + p.kPos * (posRef - pos_) + velCorrection;

  // A caminho do alvo, a roda não desce abaixo da menor velocidade que o
  // motor sustenta: abaixo disso ele pararia, e teria de vencer o atrito de
  // partida de novo (o efeito "anda, para, anda"). Adiantada, ela segue
  // devagar até a referência alcançá-la.
  float vMin = minSpeed(p);
  if (vCmd * moveDir < vMin) vCmd = moveDir * vMin;

  if (fabsf(vCmd) < 1.0f) {  // só sem calibração (vMin = 0)
    brake();
    return;
  }
  drive(vCmd, moveDir, p, dt);
}

void Wheel::controlSpeed(float speed, const Params& p, float dt) {
  if (fabsf(speed) < 1.0f) {
    brake();
    return;
  }
  int8_t dir = speed > 0 ? 1 : -1;

  // O encoder de canal único não sabe o sentido de giro: para inverter, a
  // roda primeiro para por completo, e só então gira no outro sentido.
  if (dir != currentDir_) {
    if (!stalled()) {
      brake();
      return;
    }
    currentDir_ = dir;
  }
  encoder_.setDirection(dir);

  // Abaixo da menor velocidade sustentada, o motor pararia.
  float vMin = minSpeed(p);
  if (fabsf(speed) < vMin) speed = dir * vMin;
  drive(speed, dir, p, dt);
}

// Aplica o PWM para a roda seguir a velocidade vCmd (com sinal) no sentido dir.
void Wheel::drive(float vCmd, int8_t dir, const Params& p, float dt) {
  velCmd_ = vCmd;
  float ffAbs = feedforward(fabsf(vCmd), p);

  // Partida: com a roda parada, o PWM sobe em rampa a partir de 85% do PWM de
  // partida até ela se mexer. Sai da inércia com o mínimo necessário, sem tranco.
  if (stalled()) {
    if (!stallBoostActive_) {
      stallBoostActive_ = true;
      stallBoostStartMs_ = millis();
    }
    float boost = STALL_BOOST_START * p.startPwm[index_] +
                  STALL_BOOST_RATE * (millis() - stallBoostStartMs_) * 1e-3f;
    if (ffAbs < boost) ffAbs = boost > PWM_MAX ? PWM_MAX : boost;
  } else {
    stallBoostActive_ = false;
  }

  // Em movimento, o PID não pode baixar o PWM até a roda parar.
  float minOut = p.deadzone[index_];
  pid_.setGains(p.kp, p.ki, p.kd);
  if (dir > 0) {
    pid_.setOutputLimits(minOut, PWM_MAX);
  } else {
    pid_.setOutputLimits(-PWM_MAX, -minOut);
  }

  int out = lroundf(pid_.update(vCmd - vel_, dt, dir * ffAbs));
  if (out == 0) {
    motor_.brake();
  } else {
    motor_.setPwm(out);
  }
}

// Menor velocidade (mm/s) em que a roda gira de forma contínua.
float Wheel::minSpeed(const Params& p) const {
  const FeedforwardTable& t = p.ffTable[index_];
  return t.n >= 2 ? t.speed[0] * MIN_SPEED_MARGIN : 0.0f;
}

// PWM para manter a velocidade "speed" (mm/s, positiva).
float Wheel::feedforward(float speed, const Params& p) const {
  const FeedforwardTable& t = p.ffTable[index_];
  if (t.n < 2) return p.deadzone[index_] + p.kff[index_] * speed;

  // Abaixo da menor velocidade medida, usa o menor PWM que ainda mantém a
  // roda girando: menos que isso, ela para.
  if (speed <= t.speed[0]) return t.pwm[0];

  int i = 1;
  while (i < t.n - 1 && speed > t.speed[i]) i++;
  // Interpolação linear entre os pontos i-1 e i (extrapola acima do último).
  float frac = (speed - t.speed[i - 1]) / (t.speed[i] - t.speed[i - 1]);
  float pwm = t.pwm[i - 1] + frac * (t.pwm[i] - t.pwm[i - 1]);
  return pwm > PWM_MAX ? PWM_MAX : pwm;
}

void Wheel::openLoop(int pwm) {
  velCmd_ = 0;
  if (pwm != 0) {
    currentDir_ = pwm > 0 ? 1 : -1;
    encoder_.setDirection(currentDir_);
  }
  motor_.setPwm(pwm);
}

void Wheel::brake() {
  velCmd_ = 0;
  stallBoostActive_ = false;
  pid_.reset();
  motor_.brake();
}
