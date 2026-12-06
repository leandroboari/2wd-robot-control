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
//
// O feedforward vem da curva PWM x velocidade medida pela calibração (ou de
// uma reta, antes de calibrar). Com a roda parada, o PWM sobe em rampa até
// vencer o atrito estático, que é maior que o de movimento. A caminho do alvo,
// a roda nunca desce abaixo da menor velocidade que o motor sustenta.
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

  // targetPos: posição final do deslocamento (mm).
  void control(float posRef, float velRef, float velCorrection, float targetPos,
               int8_t moveDir, const Params& p, float dt);
  // Modo velocidade (joystick): segue "speed" (mm/s, com sinal).
  void controlSpeed(float speed, const Params& p, float dt);
  void openLoop(int pwm);
  void brake();

  float pos() const { return pos_; }
  float vel() const { return vel_; }
  float velCmd() const { return velCmd_; }
  int pwm() const { return motor_.pwm(); }
  bool stalled() const;

 private:
  float feedforward(float speed, const Params& p) const;
  float minSpeed(const Params& p) const;
  void drive(float vCmd, int8_t dir, const Params& p, float dt);

  int index_;
  Motor& motor_;
  Encoder& encoder_;
  Pid pid_;
  float pos_ = 0;
  float vel_ = 0;
  float velCmd_ = 0;
  long lastTicks_ = 0;
  uint32_t lastMoveMs_ = 0;
  int8_t currentDir_ = 1;
  bool stallBoostActive_ = false;
  uint32_t stallBoostStartMs_ = 0;
};
