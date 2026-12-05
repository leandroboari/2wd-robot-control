#pragma once
// =============================================================================
// Configuração do robô 2WD
// Ajuste aqui os pinos, as medidas mecânicas e os valores padrão de controle.
// Os ganhos também podem ser alterados pela serial e salvos na flash ("save").
// =============================================================================

#include <Arduino.h>

// ----------------------------------------------------------------------------
// Pinos
// ----------------------------------------------------------------------------
constexpr uint8_t PIN_ENCODER_RIGHT = 18;
constexpr uint8_t PIN_ENCODER_LEFT  = 19;

constexpr uint8_t PIN_LEFT_IN1  = 27;  // Motor esquerdo
constexpr uint8_t PIN_LEFT_IN2  = 26;
constexpr uint8_t PIN_RIGHT_IN3 = 25;  // Motor direito
constexpr uint8_t PIN_RIGHT_IN4 = 33;

// Se um motor girar ao contrário do esperado, inverta aqui
// (ou troque os fios dele na saída da L298N).
constexpr bool LEFT_MOTOR_INVERTED  = false;
constexpr bool RIGHT_MOTOR_INVERTED = false;

// ----------------------------------------------------------------------------
// Mecânica e encoders
// ----------------------------------------------------------------------------
constexpr float WHEEL_DIAMETER_MM = 65.0f;  // Meça a sua roda
constexpr int   ENCODER_SLOTS     = 20;     // Furos do disco (disco no eixo da roda)

// Conta as bordas de subida e de descida: 40 contagens por volta.
constexpr int   ENCODER_EDGES_PER_REV = ENCODER_SLOTS * 2;
constexpr float WHEEL_CIRCUMFERENCE_MM = PI * WHEEL_DIAMETER_MM;
constexpr float MM_PER_TICK = WHEEL_CIRCUMFERENCE_MM / ENCODER_EDGES_PER_REV;
constexpr float MM_PER_SLOT = WHEEL_CIRCUMFERENCE_MM / ENCODER_SLOTS;

// Bordas mais próximas que isso são consideradas ruído do sensor.
constexpr uint32_t ENCODER_DEBOUNCE_US = 1000;
// Sem pulsos por mais que isso, a roda é considerada parada.
constexpr uint32_t ENCODER_STOP_TIMEOUT_US = 300000;

// ----------------------------------------------------------------------------
// PWM (aplicado diretamente nos pinos IN; ENA/ENB com jumper)
// ----------------------------------------------------------------------------
constexpr uint32_t PWM_FREQ_HZ = 1000;  // A L298N é lenta: frequências baixas rendem mais torque
constexpr uint8_t  PWM_RES_BITS = 10;
constexpr int      PWM_MAX = (1 << PWM_RES_BITS) - 1;  // 1023

// ----------------------------------------------------------------------------
// Laço de controle
// ----------------------------------------------------------------------------
constexpr uint32_t CONTROL_PERIOD_US = 10000;  // 100 Hz
constexpr uint32_t LOG_PERIOD_MS     = 20;     // Telemetria a 50 Hz
constexpr float    SPEED_FILTER_ALPHA = 0.5f;  // Filtro passa-baixa da velocidade (0..1)

// Fase de acomodação, depois que o perfil termina
constexpr uint32_t SETTLE_TIMEOUT_MS = 1500;

// ----------------------------------------------------------------------------
// Valores padrão (podem ser alterados pela serial)
// ----------------------------------------------------------------------------
constexpr float DEFAULT_V_MAX   = 300.0f;  // mm/s
constexpr float DEFAULT_ACCEL   = 400.0f;  // mm/s²

// PID de velocidade: erro em mm/s -> PWM
constexpr float DEFAULT_KP = 0.8f;
constexpr float DEFAULT_KI = 4.0f;
constexpr float DEFAULT_KD = 0.0f;

// Malha de posição: erro em mm -> correção de velocidade em mm/s
constexpr float DEFAULT_KPOS  = 4.0f;
// Sincronismo: diferença entre as rodas em mm -> correção em mm/s
constexpr float DEFAULT_KSYNC = 3.0f;

// Feedforward: PWM = zona_morta + kff * velocidade (use o comando "cal")
constexpr float DEFAULT_KFF      = 1.0f;   // PWM por mm/s
constexpr float DEFAULT_DEADZONE = 350.0f; // PWM mínimo para o motor girar

// Tolerância de posição para considerar o deslocamento concluído
constexpr float DEFAULT_TOLERANCE_MM = MM_PER_TICK;
