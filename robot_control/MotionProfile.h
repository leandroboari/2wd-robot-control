#pragma once
#include <stdint.h>

// Formatos de perfil de velocidade para um deslocamento.
enum class ProfileShape : uint8_t {
  Step = 0,       // Degrau: velocidade máxima desde o início (sem suavização)
  Trapezoid = 1,  // Trapezoidal: aceleração constante na partida e na parada
  SCurve = 2,     // Curva em S: aceleração senoidal, sem trancos (jerk limitado)
};

const char* profileShapeName(ProfileShape shape);

// Gera a referência de posição e velocidade ao longo do tempo para percorrer
// uma distância, respeitando velocidade máxima e aceleração máxima.
//
//   velocidade
//       ^      ______________
//       |     /              \        Trapezoidal
//       |    /                \       .
//       +---+-----------------+---> tempo
//         acelera  cruzeiro  desacelera
//
// Se a distância for curta demais para atingir a velocidade máxima, o perfil
// vira um triângulo (ou um "sino", na curva em S) com pico menor.
class MotionProfile {
 public:
  // distance com sinal (mm), vMax (mm/s) e accel (mm/s²) positivos.
  void plan(float distance, float vMax, float accel, ProfileShape shape);

  // Referência no instante t (s) desde o início do movimento.
  void sample(float t, float& pos, float& vel) const;

  float duration() const { return tTotal_; }
  float distance() const { return dir_ * dist_; }
  float peakSpeed() const { return vPeak_; }

 private:
  // Trecho de aceleração a partir do repouso, no instante t (0..tAcc_).
  void ramp(float t, float& pos, float& vel) const;

  ProfileShape shape_ = ProfileShape::Trapezoid;
  float dir_ = 1;
  float dist_ = 0;
  float vPeak_ = 0;
  float tAcc_ = 0;
  float dAcc_ = 0;
  float tCruise_ = 0;
  float tTotal_ = 0;
};
