#pragma once
#include <stdint.h>
#include "MotionProfile.h"

// Índices das rodas nos vetores de parâmetros
constexpr int LEFT = 0;
constexpr int RIGHT = 1;

// Curva medida pela calibração: PWM necessário para manter cada velocidade,
// em ordem crescente de velocidade. Captura a não linearidade do conjunto
// motor + redução + ponte H, que uma reta não representa bem.
constexpr int FF_TABLE_SIZE = 33;
struct FeedforwardTable {
  uint8_t n;                    // pontos válidos (0 = sem tabela, usa kff/dz)
  float speed[FF_TABLE_SIZE];   // mm/s, crescente
  float pwm[FF_TABLE_SIZE];
};

// Parâmetros ajustáveis em tempo de execução (serial) e salvos na flash.
struct Params {
  float vMax;          // mm/s
  float accel;         // mm/s²
  ProfileShape shape;

  float kp, ki, kd;    // PID de velocidade (mm/s -> PWM)
  float kPos;          // malha de posição (mm -> mm/s)
  float kSync;         // sincronismo entre as rodas (mm -> mm/s)

  // Feedforward por roda. Com tabela calibrada, ela é usada; sem tabela,
  // vale a reta PWM = deadzone + kff·v.
  FeedforwardTable ffTable[2];
  float kff[2];        // PWM por mm/s
  float deadzone[2];   // PWM mínimo para manter a roda girando
  float startPwm[2];   // PWM para tirar a roda da inércia (atrito de partida)

  float toleranceMm;   // tolerância de chegada

  // Campos novos entram sempre no fim, para aproveitar dados já salvos.
  float trackMm;       // distância entre os centros das rodas (giro no eixo)
};

void paramsDefaults(Params& p);
bool paramsLoad(Params& p);   // false se não houver nada salvo
void paramsSave(const Params& p);
void paramsPrint(const Params& p);
void paramsPrintTables(const Params& p);
