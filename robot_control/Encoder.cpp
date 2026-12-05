#include "Encoder.h"
#include "config.h"

static portMUX_TYPE encoderMux = portMUX_INITIALIZER_UNLOCKED;

Encoder::Encoder(uint8_t pin) : pin_(pin) {}

void Encoder::begin() {
  // Os módulos com LM393 já têm resistor de pull-up; o interno não atrapalha.
  pinMode(pin_, INPUT_PULLUP);
  lastLevel_ = digitalRead(pin_);
  attachInterruptArg(digitalPinToInterrupt(pin_), Encoder::isr, this, CHANGE);
}

void Encoder::reset() {
  portENTER_CRITICAL(&encoderMux);
  ticks_ = 0;
  lastRiseUs_ = 0;
  risePeriodUs_ = 0;
  portEXIT_CRITICAL(&encoderMux);
}

void Encoder::setDirection(int8_t dir) {
  if (dir == 0) return;
  portENTER_CRITICAL(&encoderMux);
  dir_ = dir > 0 ? 1 : -1;
  portEXIT_CRITICAL(&encoderMux);
}

void IRAM_ATTR Encoder::isr(void* arg) {
  static_cast<Encoder*>(arg)->handleEdge();
}

void IRAM_ATTR Encoder::handleEdge() {
  uint32_t now = micros();
  int level = digitalRead(pin_);

  // Mesmo nível da última borda aceita: repique do sensor, ignora.
  if (level == lastLevel_) return;
  // Bordas próximas demais: ruído, ignora.
  if (now - lastEdgeUs_ < ENCODER_DEBOUNCE_US) return;

  lastLevel_ = level;
  lastEdgeUs_ = now;

  portENTER_CRITICAL_ISR(&encoderMux);
  ticks_ += dir_;
  if (level == HIGH) {
    uint32_t period = now - lastRiseUs_;
    // Depois de uma parada, o primeiro período não vale.
    risePeriodUs_ = (lastRiseUs_ != 0 && period < ENCODER_STOP_TIMEOUT_US) ? period : 0;
    lastRiseUs_ = now;
  }
  portEXIT_CRITICAL_ISR(&encoderMux);
}

long Encoder::ticks() {
  portENTER_CRITICAL(&encoderMux);
  long t = ticks_;
  portEXIT_CRITICAL(&encoderMux);
  return t;
}

float Encoder::distanceMm() {
  return ticks() * MM_PER_TICK;
}

float Encoder::speedMmS() {
  portENTER_CRITICAL(&encoderMux);
  uint32_t period = risePeriodUs_;
  uint32_t lastRise = lastRiseUs_;
  int8_t dir = dir_;
  portEXIT_CRITICAL(&encoderMux);

  if (period == 0 || lastRise == 0) return 0.0f;

  uint32_t since = micros() - lastRise;
  if (since > ENCODER_STOP_TIMEOUT_US) return 0.0f;
  // Se o próximo pulso está demorando mais que o último período, a roda está
  // desacelerando: usa o tempo decorrido para a estimativa cair suavemente.
  if (since > period) period = since;

  return dir * MM_PER_SLOT * 1e6f / period;
}
