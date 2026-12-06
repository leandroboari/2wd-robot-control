#pragma once
#include "Encoder.h"
#include "MotionProfile.h"
#include "Motor.h"
#include "Params.h"
#include "Wheel.h"
#include "config.h"
#include <Arduino.h>

enum class LogMode : uint8_t {
  Off = 0,
  Position = 1,  // referência e posição das rodas (mm)
  Speed = 2,     // referência e velocidade das rodas (mm/s)
  Pwm = 3,       // PWM aplicado
  Csv = 4,       // tudo, em CSV, para análise em planilha/Python
};

class Robot {
 public:
  Robot();

  void begin();
  void update();  // chamar no loop(); roda o controle no período fixo

  bool move(float distanceMm);
  bool turn(float degrees);  // no próprio eixo; positivo = direita (horário)
  void stop();

  // Joystick: x (giro, + = direita) e y (frente, + = frente) entre -1 e 1;
  // maxSpeed em mm/s. Sem novos comandos por JOY_TIMEOUT_MS, o robô para.
  bool joystick(float x, float y, float maxSpeed);

  // Itinerário: uma linha por passo, "f <mm>" (negativo = ré) ou
  // "g <graus>" (positivo = direita). Retorna o número de passos, ou -1.
  int startItinerary(const String& text);

  // Estado em JSON, para a interface web.
  String statusJson();

  void openLoop(int pwmLeft, int pwmRight);
  void calibrate();
  void zeroEncoders();
  void printStatus();
  bool busy() const { return mode_ != Mode::Idle; }

  Params params;
  LogMode logMode = LogMode::Off;

 private:
  enum class Mode : uint8_t { Idle, Moving, Settling, OpenLoop, Calibrating, Joystick };
  enum class Motion : uint8_t { Straight, Turn };

  void startMotion(float arcMm, int8_t dirLeft, int8_t dirRight);
  float progress(int w);
  Wheel& wheel(int w) { return w == LEFT ? left_ : right_; }

  void runClosedLoop(float dt, bool settling);
  void updateJoystick(float dt);
  void updateItinerary();
  void finishMove(bool timedOut);
  void updateCalibration();
  void finishCalibration();
  void log();

  Motor leftMotor_;
  Motor rightMotor_;
  Encoder leftEncoder_;
  Encoder rightEncoder_;
  Wheel left_;
  Wheel right_;

  MotionProfile profile_;
  Mode mode_ = Mode::Idle;
  Motion motion_ = Motion::Straight;
  int8_t wheelDir_[2] = {1, 1};  // sentido de cada roda no movimento atual
  float turnDeg_ = 0;
  float posRef_ = 0;
  float velRef_ = 0;
  uint32_t lastControlUs_ = 0;
  uint32_t moveStartMs_ = 0;
  uint32_t settleStartMs_ = 0;
  uint32_t lastLogMs_ = 0;

  // Joystick
  float joyX_ = 0, joyY_ = 0, joyMaxSpeed_ = 0;
  float joyCmd_[2] = {0, 0};  // velocidade comandada após a rampa (mm/s)
  bool joyReversing_ = false;
  uint32_t lastJoyMs_ = 0;
  int joyCount_ = 0;           // diagnóstico: comandos no último segundo
  uint32_t joyMaxGapMs_ = 0;   // diagnóstico: maior intervalo entre comandos
  uint32_t joyReportMs_ = 0;

  // Itinerário
  static constexpr int MAX_STEPS = 40;
  struct Step {
    char type;    // 'f' = deslocamento (mm), 'g' = giro (graus)
    float value;
  };
  Step steps_[MAX_STEPS];
  float stepResult_[MAX_STEPS];  // medido pelos encoders (mm ou graus)
  int stepCount_ = 0;
  int stepIndex_ = 0;   // próximo passo a iniciar
  int stepsDone_ = 0;
  bool itinRunning_ = false;
  uint32_t nextStepMs_ = 0;
  float lastResult_ = 0;

  // Calibração: degraus de PWM em malha aberta.
  //   Fase 1 (subida): aumenta o PWM a partir do repouso até cada roda girar,
  //                    o que dá o PWM de partida (atrito estático).
  //   Fase 2 (descida): parte do PWM máximo e reduz até as rodas pararem,
  //                     o que dá a curva PWM x velocidade com a roda em movimento.
  static constexpr int CAL_STEP = 32;
  static constexpr uint32_t CAL_SETTLE_MS = 600;
  static constexpr uint32_t CAL_MEASURE_MS = 400;
  static constexpr float CAL_MIN_SPEED = 15.0f;  // mm/s: abaixo disso, parada
  bool calRisingPhase_ = true;
  int calPwmNow_ = 0;
  uint32_t calStepStartMs_ = 0;
  float calSum_[2] = {0, 0};
  int calSamples_ = 0;
  float calStart_[2] = {0, 0};
  int calCount_ = 0;
  int calPwm_[FF_TABLE_SIZE];
  float calSpeed_[2][FF_TABLE_SIZE];

  void calApplyPwm(int pwm);
};
