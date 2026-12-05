#include "Params.h"
#include <Preferences.h>
#include "config.h"

// Mude este número se alterar a struct Params, para descartar dados antigos.
static constexpr uint32_t PARAMS_VERSION = 1;
static const char* NVS_NAMESPACE = "robot2wd";

void paramsDefaults(Params& p) {
  p.vMax = DEFAULT_V_MAX;
  p.accel = DEFAULT_ACCEL;
  p.shape = ProfileShape::Trapezoid;
  p.kp = DEFAULT_KP;
  p.ki = DEFAULT_KI;
  p.kd = DEFAULT_KD;
  p.kPos = DEFAULT_KPOS;
  p.kSync = DEFAULT_KSYNC;
  for (int i = 0; i < 2; i++) {
    p.kff[i] = DEFAULT_KFF;
    p.deadzone[i] = DEFAULT_DEADZONE;
  }
  p.toleranceMm = DEFAULT_TOLERANCE_MM;
}

bool paramsLoad(Params& p) {
  Preferences prefs;
  if (!prefs.begin(NVS_NAMESPACE, true)) return false;
  bool ok = prefs.getUInt("version", 0) == PARAMS_VERSION &&
            prefs.getBytesLength("params") == sizeof(Params);
  if (ok) prefs.getBytes("params", &p, sizeof(Params));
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
  Serial.printf("Feedforward:   kff esq=%.3f dir=%.3f\n", p.kff[LEFT], p.kff[RIGHT]);
  Serial.printf("Zona morta:    dz  esq=%.0f dir=%.0f (PWM max %d)\n",
                p.deadzone[LEFT], p.deadzone[RIGHT], PWM_MAX);
  Serial.printf("Tolerancia:    %.1f mm\n", p.toleranceMm);
  Serial.printf("Roda: %.1f mm de diametro, %.2f mm por contagem\n", WHEEL_DIAMETER_MM, MM_PER_TICK);
}
