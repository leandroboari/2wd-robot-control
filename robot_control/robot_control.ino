// =============================================================================
// Tico - robô 2WD com controle de deslocamento, giro e partida suave
//
// Hardware: ESP32, ponte H dupla MX1508, 2 motores DC 5 V com redução e
// 2 encoders ópticos com discos de 20 furos.
//
// Controle pelo Wi-Fi: conecte-se à rede "Tico" (senha em config.h) e abra
// http://192.168.4.1. Também dá para usar o Monitor Serial a 115200 baud
// (fim de linha: "Nova linha"); digite "h" para ver os comandos.
// =============================================================================

#include "Commands.h"
#include "Robot.h"
#include "WebUi.h"
#include "config.h"

Robot robot;
SemaphoreHandle_t robotLock;

void setup() {
  Serial.begin(115200);
  delay(300);

  robotLock = xSemaphoreCreateMutex();
  robot.begin();
  bool loaded = paramsLoad(robot.params);

  Serial.println(F("\nTico pronto."));
  Serial.println(loaded ? F("Parametros carregados da flash.")
                        : F("Usando parametros padrao de config.h."));
  webBegin(robot, robotLock);
  commandsPrintHelp();
}

void loop() {
  xSemaphoreTake(robotLock, portMAX_DELAY);
  commandsPoll(robot);
  robot.update();
  xSemaphoreGive(robotLock);
  delay(1);  // dá espaço para a tarefa do servidor pegar a trava
}
