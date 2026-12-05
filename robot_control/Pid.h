#pragma once

// PID com feedforward, saturação da saída e anti-windup por integração
// condicional (o integrador para de acumular quando a saída está saturada
// e o erro empurraria ainda mais para a saturação).
class Pid {
 public:
  void setGains(float kp, float ki, float kd);
  void setOutputLimits(float minOut, float maxOut);
  void reset();

  // Retorna feedforward + P + I + D, limitado à faixa configurada.
  float update(float error, float dt, float feedforward = 0.0f);

 private:
  float kp_ = 0, ki_ = 0, kd_ = 0;
  float minOut_ = -1e9f, maxOut_ = 1e9f;
  float integral_ = 0;
  float prevError_ = 0;
  bool first_ = true;
};
