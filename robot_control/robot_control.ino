// =============================================================================
// Robô 2WD - controle de deslocamento com partida e parada suaves
//
// Hardware: ESP32, ponte H dupla MX1508, 2 motores DC 5 V com redução e
// 2 encoders ópticos com discos de 20 furos.
//
// Abra o Monitor Serial a 115200 baud (fim de linha: "Nova linha") e digite
// "h" para ver os comandos. Pinos e parâmetros ficam em config.h.
// =============================================================================

#include "Commands.h"
#include "Robot.h"
#include "config.h"

Robot robot;

void setup() {
  Serial.begin(115200);
  delay(300);

  robot.begin();
  bool loaded = paramsLoad(robot.params);

  Serial.println(F("\nRobo 2WD pronto."));
  Serial.println(loaded ? F("Parametros carregados da flash.")
                        : F("Usando parametros padrao de config.h."));
  commandsPrintHelp();
}

void loop() {
  commandsPoll(robot);
  robot.update();
}
