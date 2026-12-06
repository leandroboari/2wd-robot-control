#pragma once
#include <Arduino.h>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>
#include "Robot.h"

// Interface web do Tico: Wi-Fi, página e API HTTP.
//
// O servidor roda numa tarefa própria no núcleo 0, para que uma conexão lenta
// nunca atrase o laço de controle (loop(), no núcleo 1). Os dois lados só
// mexem no robô segurando "lock".
//
// API:
//   GET  /                 página
//   GET  /api/status       estado em JSON
//   GET  /api/joy?x=&y=&v= joystick (x, y entre -1 e 1; v = vel. máx. em mm/s)
//   POST /api/stop         para tudo
//   POST /api/itinerary    corpo em texto: "f <mm>" ou "g <graus>", um por linha
void webBegin(Robot& robot, SemaphoreHandle_t lock);
