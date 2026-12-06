#include "Params.h"
#include <Preferences.h>
#include <stddef.h>
#include "config.h"

// Mude este número se alterar a struct Params, para descartar dados antigos.
static constexpr uint32_t PARAMS_VERSION = 3;
static_assert(DEFAULT_FF_POINTS <= FF_TABLE_SIZE, "tabela padrao maior que FF_TABLE_SIZE");
static const char* NVS_NAMESPACE = "robot2wd";

void paramsDefaults(Params& p) {
  p.vMax = DEFAULT_V_MAX;
  p.accel = DEFAULT_ACCEL;
  p.shape = static_cast<ProfileShape>(DEFAULT_PROFILE);
  p.kp = DEFAULT_KP;
  p.ki = DEFAULT_KI;
  p.kd = DEFAULT_KD;
  p.kPos = DEFAULT_KPOS;
  p.kSync = DEFAULT_KSYNC;
  const float* speeds[2] = {DEFAULT_FF_SPEED_LEFT, DEFAULT_FF_SPEED_RIGHT};
  for (int w = 0; w < 2; w++) {
    p.kff[w] = DEFAULT_KFF;
    p.deadzone[w] = DEFAULT_DEADZONE;
    FeedforwardTable& t = p.ffTable[w];
    t.n = DEFAULT_FF_POINTS;
    for (int i = 0; i < DEFAULT_FF_POINTS; i++) {
      t.speed[i] = speeds[w][i];
      t.pwm[i] = DEFAULT_FF_PWM[i];
    }
  }
  p.startPwm[LEFT] = DEFAULT_START_PWM_LEFT;
  p.startPwm[RIGHT] = DEFAULT_START_PWM_RIGHT;
  p.toleranceMm = DEFAULT_TOLERANCE_MM;
  p.trackMm = DEFAULT_TRACK_MM;
}

bool paramsLoad(Params& p) {
  Preferences prefs;
  if (!prefs.begin(NVS_NAMESPACE, true)) return false;
  uint32_t version = prefs.getUInt("version", 0);
  size_t len = prefs.getBytesLength("params");
  bool ok = false;
  if (version == PARAMS_VERSION && len == sizeof(Params)) {
    ok = prefs.getBytes("params", &p, sizeof(Params)) == sizeof(Params);
  } else if (version == 2 && len == offsetof(Params, trackMm)) {
    // Versão 2 não tinha a distância entre as rodas: carrega o resto
    // (inclusive a calibração) e usa o valor padrão para ela.
    Params loaded;
    paramsDefaults(loaded);
    ok = prefs.getBytes("params", &loaded, len) == len;
    if (ok) p = loaded;
  }
  prefs.end();
  return ok;
}

void paramsSave(const Params& p) {
  Preferences prefs;
  prefs.begin(NVS_NAMESPACE, false);
  prefs.putUInt("version", PARAMS_VERSION);
  prefs.putBytes("params", &p, sizeof(Params));
  prefs.end();
}

void paramsPrint(const Params& p) {
  Serial.println(F("--- Parametros ---"));
  Serial.printf("Perfil:        %s\n", profileShapeName(p.shape));
  Serial.printf("Vel. maxima:   %.1f cm/s\n", p.vMax / 10);
  Serial.printf("Aceleracao:    %.1f cm/s2\n", p.accel / 10);
  Serial.printf("PID velocidade: kp=%.3f ki=%.3f kd=%.4f\n", p.kp, p.ki, p.kd);
  Serial.printf("Malha posicao: kpos=%.2f  sincronismo: ksync=%.2f\n", p.kPos, p.kSync);
  for (int w = 0; w < 2; w++) {
    const char* name = w == LEFT ? "esq" : "dir";
    if (p.ffTable[w].n >= 2) {
      Serial.printf("Feedforward %s: tabela calibrada, %d pontos (comando 'ff' mostra)\n",
                    name, p.ffTable[w].n);
    } else {
      Serial.printf("Feedforward %s: reta, kff=%.3f dz=%.0f\n", name, p.kff[w], p.deadzone[w]);
    }
  }
  Serial.printf("PWM de partida: esq=%.0f dir=%.0f (PWM max %d)\n",
                p.startPwm[LEFT], p.startPwm[RIGHT], PWM_MAX);
  Serial.printf("Tolerancia:    %.1f mm\n", p.toleranceMm);
  Serial.printf("Roda: %.1f mm de diametro, %.2f mm por contagem\n", WHEEL_DIAMETER_MM, MM_PER_TICK);
  Serial.printf("Distancia entre as rodas (bitola): %.1f mm\n", p.trackMm);
}

void paramsPrintTables(const Params& p) {
  for (int w = 0; w < 2; w++) {
    const FeedforwardTable& t = p.ffTable[w];
    Serial.printf("Roda %s: ", w == LEFT ? "esquerda" : "direita");
    if (t.n < 2) {
      Serial.printf("sem tabela (reta kff=%.3f dz=%.0f)\n", p.kff[w], p.deadzone[w]);
      continue;
    }
    Serial.printf("%d pontos (mm/s -> PWM)\n", t.n);
    for (int i = 0; i < t.n; i++) {
      Serial.printf("  %6.1f -> %4.0f\n", t.speed[i], t.pwm[i]);
    }
  }
}
