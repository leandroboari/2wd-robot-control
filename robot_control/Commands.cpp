#include "Commands.h"
#include <stdlib.h>
#include <string.h>

static char line[64];
static size_t lineLen = 0;

void commandsPrintHelp() {
  Serial.println(F(
      "\n=== Robo 2WD - comandos (distancias em cm, velocidades em cm/s) ===\n"
      "Movimento\n"
      "  f <cm>            anda para frente\n"
      "  r <cm>            anda de re\n"
      "  gd <graus>        gira no proprio eixo para a direita (horario)\n"
      "  ge <graus>        gira no proprio eixo para a esquerda (anti-horario)\n"
      "  s                 para (freia)\n"
      "Perfil de velocidade\n"
      "  perfil <0|1|2>    0=degrau (sem suavizacao) 1=trapezio 2=curva-s\n"
      "  v <cm/s>          velocidade maxima\n"
      "  a <cm/s2>         aceleracao maxima\n"
      "Ganhos\n"
      "  kp|ki|kd <valor>  PID de velocidade\n"
      "  kpos <valor>      malha de posicao\n"
      "  ksync <valor>     sincronismo entre as rodas\n"
      "  kff <esq> [dir]   feedforward em reta (PWM por mm/s); descarta a tabela\n"
      "  dz <esq> [dir]    zona morta da reta (PWM minimo); descarta a tabela\n"
      "  partida <e> [d]   PWM para tirar a roda da inercia\n"
      "  ff                mostra as tabelas de feedforward calibradas\n"
      "  tol <mm>          tolerancia de chegada\n"
      "  bitola <mm>       distancia entre os centros das rodas (giro)\n"
      "Testes\n"
      "  pwm <esq> [dir]   malha aberta, -1023..1023 ('s' para parar)\n"
      "  cal               mede a curva PWM x velocidade de cada roda (robo suspenso)\n"
      "  st                estado e encoders\n"
      "  zero              zera os encoders\n"
      "  log <0..4>        0=off 1=posicao 2=velocidade 3=pwm 4=csv\n"
      "Parametros\n"
      "  cfg               mostra os parametros\n"
      "  save | load       salva / carrega da flash\n"
      "  default           volta aos valores padrao\n"
      "  h                 esta ajuda\n"));
}

static bool parseFloat(const char* s, float& out) {
  if (s == nullptr) return false;
  char* end;
  out = strtof(s, &end);
  return end != s;
}

static void requireIdle(Robot& robot) {
  if (robot.busy()) robot.stop();
}

static void execute(Robot& robot, char* text) {
  char* cmd = strtok(text, " \t");
  if (cmd == nullptr) return;
  char* arg1 = strtok(nullptr, " \t");
  char* arg2 = strtok(nullptr, " \t");
  float v1 = 0, v2 = 0;
  bool has1 = parseFloat(arg1, v1);
  bool has2 = parseFloat(arg2, v2);
  Params& p = robot.params;

  if (!strcmp(cmd, "f") || !strcmp(cmd, "r")) {
    if (!has1) { Serial.println(F("Uso: f <cm> ou r <cm>")); return; }
    requireIdle(robot);
    float mm = fabsf(v1) * 10;
    robot.move(cmd[0] == 'f' ? mm : -mm);

  } else if (!strcmp(cmd, "gd") || !strcmp(cmd, "ge")) {
    if (!has1) { Serial.println(F("Uso: gd <graus> ou ge <graus>")); return; }
    requireIdle(robot);
    robot.turn(cmd[1] == 'd' ? fabsf(v1) : -fabsf(v1));

  } else if (!strcmp(cmd, "bitola")) {
    if (!has1 || v1 <= 0) { Serial.println(F("Uso: bitola <mm>")); return; }
    p.trackMm = v1;
    Serial.printf("Distancia entre as rodas: %.1f mm\n", v1);

  } else if (!strcmp(cmd, "s")) {
    robot.stop();

  } else if (!strcmp(cmd, "perfil")) {
    if (!has1 || v1 < 0 || v1 > 2) { Serial.println(F("Uso: perfil <0|1|2>")); return; }
    p.shape = static_cast<ProfileShape>(static_cast<int>(v1));
    Serial.printf("Perfil: %s\n", profileShapeName(p.shape));

  } else if (!strcmp(cmd, "v")) {
    if (!has1 || v1 <= 0) { Serial.println(F("Uso: v <cm/s>")); return; }
    p.vMax = v1 * 10;
    Serial.printf("Velocidade maxima: %.1f cm/s\n", v1);

  } else if (!strcmp(cmd, "a")) {
    if (!has1 || v1 <= 0) { Serial.println(F("Uso: a <cm/s2>")); return; }
    p.accel = v1 * 10;
    Serial.printf("Aceleracao maxima: %.1f cm/s2\n", v1);

  } else if (!strcmp(cmd, "kp") || !strcmp(cmd, "ki") || !strcmp(cmd, "kd") ||
             !strcmp(cmd, "kpos") || !strcmp(cmd, "ksync") || !strcmp(cmd, "tol")) {
    if (!has1 || v1 < 0) { Serial.printf("Uso: %s <valor>\n", cmd); return; }
    if (!strcmp(cmd, "kp")) p.kp = v1;
    else if (!strcmp(cmd, "ki")) p.ki = v1;
    else if (!strcmp(cmd, "kd")) p.kd = v1;
    else if (!strcmp(cmd, "kpos")) p.kPos = v1;
    else if (!strcmp(cmd, "ksync")) p.kSync = v1;
    else p.toleranceMm = v1;
    Serial.printf("%s = %.4f\n", cmd, v1);

  } else if (!strcmp(cmd, "kff") || !strcmp(cmd, "dz") || !strcmp(cmd, "partida")) {
    if (!has1 || v1 < 0) { Serial.printf("Uso: %s <esq> [dir]\n", cmd); return; }
    float* target = !strcmp(cmd, "kff") ? p.kff : !strcmp(cmd, "dz") ? p.deadzone : p.startPwm;
    target[LEFT] = v1;
    target[RIGHT] = has2 ? v2 : v1;
    Serial.printf("%s: esq=%.3f dir=%.3f\n", cmd, target[LEFT], target[RIGHT]);
    if (strcmp(cmd, "partida") && (p.ffTable[LEFT].n || p.ffTable[RIGHT].n)) {
      p.ffTable[LEFT].n = p.ffTable[RIGHT].n = 0;
      Serial.println(F("Tabelas calibradas descartadas: o feedforward agora e a reta kff/dz."));
    }

  } else if (!strcmp(cmd, "ff")) {
    paramsPrintTables(p);

  } else if (!strcmp(cmd, "pwm")) {
    if (!has1) { Serial.println(F("Uso: pwm <esq> [dir]")); return; }
    int l = constrain(static_cast<int>(v1), -PWM_MAX, PWM_MAX);
    int r = has2 ? constrain(static_cast<int>(v2), -PWM_MAX, PWM_MAX) : l;
    requireIdle(robot);
    robot.openLoop(l, r);
    if (robot.logMode == LogMode::Off) Serial.printf("Malha aberta: esq=%d dir=%d\n", l, r);

  } else if (!strcmp(cmd, "cal")) {
    requireIdle(robot);
    robot.calibrate();

  } else if (!strcmp(cmd, "st")) {
    robot.printStatus();

  } else if (!strcmp(cmd, "zero")) {
    robot.zeroEncoders();
    Serial.println(F("Encoders zerados."));

  } else if (!strcmp(cmd, "log")) {
    if (!has1 || v1 < 0 || v1 > 4) { Serial.println(F("Uso: log <0..4>")); return; }
    robot.logMode = static_cast<LogMode>(static_cast<int>(v1));

  } else if (!strcmp(cmd, "cfg")) {
    paramsPrint(p);

  } else if (!strcmp(cmd, "save")) {
    paramsSave(p);
    Serial.println(F("Parametros salvos na flash."));

  } else if (!strcmp(cmd, "load")) {
    Serial.println(paramsLoad(p) ? F("Parametros carregados.") : F("Nada salvo na flash."));

  } else if (!strcmp(cmd, "default")) {
    paramsDefaults(p);
    Serial.println(F("Parametros padrao restaurados (use 'save' para gravar)."));

  } else if (!strcmp(cmd, "h") || !strcmp(cmd, "help") || !strcmp(cmd, "?")) {
    commandsPrintHelp();

  } else {
    Serial.printf("Comando desconhecido: '%s' (h para ajuda)\n", cmd);
  }
}

void commandsPoll(Robot& robot) {
  while (Serial.available()) {
    char c = Serial.read();
    if (c == '\n' || c == '\r') {
      if (lineLen > 0) {
        line[lineLen] = '\0';
        for (size_t i = 0; i < lineLen; i++) line[i] = tolower(line[i]);
        execute(robot, line);
        lineLen = 0;
      }
    } else if (lineLen < sizeof(line) - 1) {
      line[lineLen++] = c;
    }
  }
}
