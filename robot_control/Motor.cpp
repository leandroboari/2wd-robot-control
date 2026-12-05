#include "Motor.h"
#include "config.h"

// No LEDC do ESP32, duty = 2^resolução deixa a saída sempre em nível alto.
static constexpr uint32_t PWM_FULL_ON = 1u << PWM_RES_BITS;

#if ESP_ARDUINO_VERSION_MAJOR < 3
uint8_t Motor::nextChannel_ = 0;
#endif

Motor::Motor(uint8_t pinA, uint8_t pinB, bool inverted)
    : pinA_(pinA), pinB_(pinB), inverted_(inverted) {}

void Motor::begin() {
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcAttach(pinA_, PWM_FREQ_HZ, PWM_RES_BITS);
  ledcAttach(pinB_, PWM_FREQ_HZ, PWM_RES_BITS);
#else
  chA_ = nextChannel_++;
  chB_ = nextChannel_++;
  ledcSetup(chA_, PWM_FREQ_HZ, PWM_RES_BITS);
  ledcSetup(chB_, PWM_FREQ_HZ, PWM_RES_BITS);
  ledcAttachPin(pinA_, chA_);
  ledcAttachPin(pinB_, chB_);
#endif
  coast();
}

void Motor::write(uint8_t pin, uint32_t duty) {
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcWrite(pin, duty);
#else
  ledcWrite(pin == pinA_ ? chA_ : chB_, duty);
#endif
}

void Motor::setPwm(int pwm) {
  pwm = constrain(pwm, -PWM_MAX, PWM_MAX);
  pwm_ = pwm;
  if (inverted_) pwm = -pwm;

  if (pwm > 0) {
    write(pinB_, 0);
    write(pinA_, pwm);
  } else if (pwm < 0) {
    write(pinA_, 0);
    write(pinB_, -pwm);
  } else {
    coast();
  }
}

void Motor::brake() {
  pwm_ = 0;
  write(pinA_, PWM_FULL_ON);
  write(pinB_, PWM_FULL_ON);
}

void Motor::coast() {
  pwm_ = 0;
  write(pinA_, 0);
  write(pinB_, 0);
}
