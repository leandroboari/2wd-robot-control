#pragma once
#include <Arduino.h>
#include <esp_arduino_version.h>

// Um canal da ponte H L298N, com o PWM aplicado diretamente nos pinos IN
// (ENA/ENB ficam com o jumper, sempre habilitados).
//
//   Frente: INa = PWM, INb = 0
//   Ré:     INa = 0,   INb = PWM
//   Freio:  INa = 1,   INb = 1  (motor em curto, para rápido)
//   Livre:  INa = 0,   INb = 0  (motor solto, para por inércia)
class Motor {
 public:
  Motor(uint8_t pinA, uint8_t pinB, bool inverted);

  void begin();
  void setPwm(int pwm);  // -PWM_MAX .. PWM_MAX
  void brake();
  void coast();
  int pwm() const { return pwm_; }

 private:
  void write(uint8_t pin, uint32_t duty);

  uint8_t pinA_;
  uint8_t pinB_;
  bool inverted_;
  int pwm_ = 0;
#if ESP_ARDUINO_VERSION_MAJOR < 3
  uint8_t chA_ = 0;
  uint8_t chB_ = 0;
  static uint8_t nextChannel_;
#endif
};
