#pragma once
#include "Robot.h"

// Lê comandos de texto pela serial (uma linha por comando) e os executa.
void commandsPrintHelp();
void commandsPoll(Robot& robot);
