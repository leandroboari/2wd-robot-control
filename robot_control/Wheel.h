#pragma once
#include "Encoder.h"
#include "Motor.h"
#include "Params.h"
#include "Pid.h"

// Controle de uma roda: junta motor, encoder e PID.
//
// Lei de controle (em cascata):
//   velCmd = velRef + kpos·(posRef - pos) + correção_de_sincronismo
//   pwm    = feedforward(velCmd) + PID(velCmd - vel)
//   feedforward(v) = zona_morta + kff·|v|
//
// O PWM fica restrito ao sentido do deslocamento: se a roda passar do ponto,
// ela freia em vez de inverter. Isso mantém o encoder de canal único contando
// no sentido certo.
class Wheel {
 public:
  Wheel(int index, Motor& motor, Encoder& encoder);

  void begin();
  void reset();
  void readSensors();

  void control(float posRef, float velRef, float velCorrection, int8_t moveDir,
               const Params& p, float dt);
  void openLoop(int pwm);
  void brake();

  float pos() const { return pos_; }
  float vel() const { return vel_; }
  float velCmd() const { return velCmd_; }
  int pwm() const { return motor_.pwm(); }

 private:
  int index_;
  Motor& motor_;
  Encoder& encoder_;
  Pid pid_;
  float pos_ = 0;
  float vel_ = 0;
  float velCmd_ = 0;
};
