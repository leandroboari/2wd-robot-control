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
// (ou troque os fios dele na saída da MX1508).
constexpr bool LEFT_MOTOR_INVERTED  = false;
constexpr bool RIGHT_MOTOR_INVERTED = false;

// ----------------------------------------------------------------------------
// Mecânica e encoders
// ----------------------------------------------------------------------------
constexpr float WHEEL_DIAMETER_MM = 65.0f;  // Meça a sua roda
constexpr int   ENCODER_SLOTS     = 20;     // Furos do disco (disco no eixo da roda)
// Distância entre os centros das bandas de rodagem das duas rodas (bitola).
// Usada no giro: meça no seu robô e ajuste com o comando "bitola".
constexpr float DEFAULT_TRACK_MM  = 115.0f;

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
// PWM (aplicado diretamente nos pinos IN da MX1508)
// ----------------------------------------------------------------------------
// A calibração ("cal") foi medida nesta frequência: se mudar, calibre de novo.
constexpr uint32_t PWM_FREQ_HZ = 1000;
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
constexpr float DEFAULT_V_MAX   = 200.0f;  // mm/s
constexpr float DEFAULT_ACCEL   = 400.0f;  // mm/s²
// Formato do perfil: 0 = degrau, 1 = trapézio, 2 = curva em S
constexpr uint8_t DEFAULT_PROFILE = 2;

// PID de velocidade: erro em mm/s -> PWM
constexpr float DEFAULT_KP = 0.8f;
constexpr float DEFAULT_KI = 4.0f;
constexpr float DEFAULT_KD = 0.0f;

// Malha de posição: erro em mm -> correção de velocidade em mm/s
constexpr float DEFAULT_KPOS  = 4.0f;
// Sincronismo: diferença entre as rodas em mm -> correção em mm/s
constexpr float DEFAULT_KSYNC = 3.0f;

// Feedforward padrão: curva PWM x velocidade medida com "cal" neste robô
// (robô suspenso, MX1508, 18650). Um novo "cal" + "save" substitui estes
// valores pelos medidos, sem precisar mudar o código.
constexpr int DEFAULT_FF_POINTS = 27;
constexpr float DEFAULT_FF_PWM[DEFAULT_FF_POINTS] = {
    192, 224, 256, 288, 320, 352, 384, 416, 448, 480, 512, 544, 576, 608,
    640, 672, 704, 736, 768, 800, 832, 864, 896, 928, 960, 992, 1023};
constexpr float DEFAULT_FF_SPEED_LEFT[DEFAULT_FF_POINTS] = {  // mm/s
    36.8,  66.7,  94.6,  123.0, 154.0, 178.7, 204.7, 226.8, 249.2,
    267.9, 287.0, 303.3, 317.5, 329.5, 342.1, 358.9, 367.6, 373.7,
    380.3, 387.1, 395.4, 399.4, 407.8, 413.9, 420.7, 426.8, 449.9};
constexpr float DEFAULT_FF_SPEED_RIGHT[DEFAULT_FF_POINTS] = {  // mm/s
    39.1,  69.7,  97.6,  125.2, 150.9, 180.4, 207.7, 228.1, 245.0,
    261.6, 285.5, 304.7, 317.7, 327.3, 342.8, 355.8, 362.8, 371.4,
    373.5, 381.8, 386.5, 389.9, 399.8, 406.5, 411.5, 417.9, 442.0};
constexpr float DEFAULT_START_PWM_LEFT  = 448.0f;  // PWM para tirar a roda da inércia
constexpr float DEFAULT_START_PWM_RIGHT = 480.0f;

// Reta usada só se a tabela for descartada (comandos "kff" e "dz").
constexpr float DEFAULT_KFF      = 1.0f;    // PWM por mm/s
constexpr float DEFAULT_DEADZONE = 192.0f;  // PWM mínimo para manter o motor girando

// Sem nenhuma contagem do encoder por este tempo, a roda é considerada
// parada e recebe o PWM de partida.
constexpr uint32_t STALL_TIMEOUT_MS = 200;

// Partida suave: com a roda parada, o PWM começa nesta fração do PWM de
// partida e sobe a esta taxa até a roda se mexer.
constexpr float STALL_BOOST_START = 0.85f;
constexpr float STALL_BOOST_RATE  = 800.0f;  // PWM por segundo

// A caminho do alvo, a velocidade mínima comandada é a menor velocidade
// sustentada medida na calibração vezes esta margem.
constexpr float MIN_SPEED_MARGIN = 1.1f;

// ----------------------------------------------------------------------------
// Joystick (interface web)
// ----------------------------------------------------------------------------
constexpr uint32_t JOY_TIMEOUT_MS = 500;      // sem comandos por isso, para
constexpr float JOY_DEADZONE = 0.08f;         // folga no centro do joystick
constexpr float JOY_TURN_GAIN = 0.6f;         // quanto o eixo x faz girar
// De ré o giro se inverte (como num carro). Entra em ré abaixo de -ON e sai
// acima de -OFF no eixo y.
constexpr float JOY_REVERSE_ON  = 0.2f;
constexpr float JOY_REVERSE_OFF = 0.1f;
constexpr float JOY_MAX_SPEED_LIMIT = 450.0f; // mm/s, limite do controle deslizante

// ----------------------------------------------------------------------------
// Itinerário (interface web)
// ----------------------------------------------------------------------------
constexpr uint32_t ITIN_PAUSE_MS = 400;          // pausa entre passos
constexpr float ITIN_MAX_DISTANCE_MM = 5000.0f;  // maior distância por passo
constexpr float ITIN_MAX_ANGLE_DEG = 3600.0f;    // maior giro por passo

// ----------------------------------------------------------------------------
// Wi-Fi
// ----------------------------------------------------------------------------
// Por padrão o robô cria a própria rede. Para usar uma rede existente,
// preencha WIFI_SSID e WIFI_PASSWORD; se não conectar em 15 s, ele volta a
// criar a própria rede.
constexpr const char* WIFI_SSID = "";
constexpr const char* WIFI_PASSWORD = "";
constexpr const char* AP_SSID = "Tico";
constexpr const char* AP_PASSWORD = "tico1234";  // mínimo de 8 caracteres
constexpr const char* HOSTNAME = "tico";  // http://tico.local

// Tolerância de posição para considerar o deslocamento concluído. A posição
// só muda de contagem em contagem; com meia contagem, a roda para na contagem
// mais próxima do alvo. Uma contagem inteira deixaria parar uma antes.
constexpr float DEFAULT_TOLERANCE_MM = 2.5f;  // cerca de meia contagem
