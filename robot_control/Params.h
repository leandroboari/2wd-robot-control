#pragma once
#include "MotionProfile.h"

// Índices das rodas nos vetores de parâmetros
constexpr int LEFT = 0;
constexpr int RIGHT = 1;

// Parâmetros ajustáveis em tempo de execução (serial) e salvos na flash.
struct Params {
  float vMax;          // mm/s
  float accel;         // mm/s²
  ProfileShape shape;

  float kp, ki, kd;    // PID de velocidade (mm/s -> PWM)
  float kPos;          // malha de posição (mm -> mm/s)
  float kSync;         // sincronismo entre as rodas (mm -> mm/s)

  float kff[2];        // feedforward por roda (PWM por mm/s)
  float deadzone[2];   // PWM mínimo por roda

  float toleranceMm;   // tolerância de chegada
};

void paramsDefaults(Params& p);
bool paramsLoad(Params& p);   // false se não houver nada salvo
void paramsSave(const Params& p);
void paramsPrint(const Params& p);
