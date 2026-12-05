#pragma once
#include <Arduino.h>

// Encoder óptico de canal único (disco com furos + sensor tipo LM393).
//
// Um canal só não informa o sentido de giro. Por isso o sentido é informado
// por quem comanda o motor, via setDirection(). O controlador nunca inverte o
// sentido do motor no meio de um deslocamento, o que mantém a contagem correta.
//
// A velocidade é medida pelo período entre bordas de subida (sempre do mesmo
// tipo), o que é bem mais preciso do que contar pulsos numa janela curta
// quando há poucos pulsos por volta.
class Encoder {
 public:
  explicit Encoder(uint8_t pin);

  void begin();
  void reset();

  void setDirection(int8_t dir);  // +1 frente, -1 ré
  long ticks();
  float distanceMm();
  float speedMmS();  // com sinal

 private:
  static void isr(void* arg);
  void handleEdge();

  uint8_t pin_;
  volatile long ticks_ = 0;
  volatile int8_t dir_ = 1;
  volatile int lastLevel_ = 0;
  volatile uint32_t lastEdgeUs_ = 0;
  volatile uint32_t lastRiseUs_ = 0;
  volatile uint32_t risePeriodUs_ = 0;
};
