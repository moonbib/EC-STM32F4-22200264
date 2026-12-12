/*----------------------------------------------------------------\
@ Embedded Controller by Young-Keun Kim - Handong Global University
Author           : [Yejun Lee, Jueon Moon]
Created          : 07-12-2026
Modified         : 12-12-2026
Language/ver     : C in VS Code

Description      : Jedi Simulator - Game Control Library

                   Manages game states, enemy detection,
                   damage calculation, and battle results.
/----------------------------------------------------------------*/

#ifndef JEDI_GAME_H
#define JEDI_GAME_H

// Include Libraries
#include "ecSTM32F4v2.h"
#include "jediCommon.h"
#include <stdint.h>
#include <stdbool.h>

// Enemy Detection Parameters
#define ENEMY_DETECT_DISTANCE    40.0f   // Detection distance [cm]
#define ENEMY_DETECT_COUNT       3       // Consecutive detections

// Player hit parameters (one hit per approach)
#define PLAYER_HIT_DISTANCE      4.0f    // Hit at <= 4 cm
#define PLAYER_REARM_DISTANCE    6.0f    // Rearm at > 6 cm
#define PLAYER_HIT_COOLDOWN      300U   // Minimum interval [ms]

// Game Statistics
typedef struct
{
    uint32_t enemyHP;
    uint32_t playerHP;
    uint32_t playerHits;
    uint32_t weakHits;
    uint32_t strongHits;
    uint32_t battleTime;
    uint32_t score;

} GameStats_t;

// Function Prototypes
void Game_init(void);
void Game_update(void);

// Input State Control
void Game_setInputs(bool power, bool grip);

// Enemy Detection
void Game_onDistance(float distance, bool valid);

// Attack Processing
uint32_t Game_attack(Attack_t attack);
uint32_t Game_takeHit(float distance, bool valid);

// Game Information
Mode_t Game_getMode(void);
uint32_t Game_getHP(void);
uint32_t Game_getPlayerHP(void);
GameStats_t Game_getStats(void);

const char *Game_getModeName(void);

#endif  // JEDI_GAME_H
