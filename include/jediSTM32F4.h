/*----------------------------------------------------------------\
@ Embedded Controller by Young-Keun Kim - Handong Global University
Author           : [Yejun Lee, Jueon Moon]
Created          : 10-12-2026
Modified         : 10-12-2026
Language/ver     : C in VS Code

Description      : Jedi Simulator - Integrated Library Header
/----------------------------------------------------------------*/

#ifndef JEDI_STM32F4_H
#define JEDI_STM32F4_H

// Standard Libraries
#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include <math.h>

// EC Libraries
#include "ecSTM32F4v2.h"

// Common Libraries
#include "jediCommon.h"
#include "jediProtocol.h"

// Sensor Libraries
#include "jediButton.h"
#include "jediFSR.h"
#include "jediMPU6050.h"
#include "jediUltrasonic.h"

// Actuator Libraries
#include "jediMotor.h"
#include "jediWS2812.h"
#include "jediSound.h"

// Game Libraries
#include "jediAttack.h"
#include "jediGame.h"
#include "jediTerminal.h"

#endif  // JEDI_STM32F4_H