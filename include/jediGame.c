/*----------------------------------------------------------------\
@ Embedded Controller by Young-Keun Kim - Handong Global University
Author           : [Yejun Lee, Jueon Moon]
Created          : 07-12-2026
Modified         : 12-12-2026
Language/ver     : C in VS Code

Description      : Jedi Simulator - Game Control Library

                   Implements game FSM, enemy detection,
                   attack processing, and score management.
/----------------------------------------------------------------*/

#include "jediGame.h"
#include "jediUltrasonic.h"
#include <math.h>

// Global Variables
static Mode_t gameMode = MODE_OFF;

static bool powerState = false;
static bool waitForRelease = false;
static uint8_t detectCount = 0;
static bool hitArmed = true;
static uint32_t lastHitTime = 0;

static uint32_t modeStartTime = 0;
static uint32_t battleStartTime = 0;

static GameStats_t gameStats;


// Reset Game Statistics
static void Game_resetRound(void)
{
    gameStats.enemyHP = MAX_HP;
    gameStats.playerHP = PLAYER_MAX_HP;
    gameStats.playerHits = 0;
    hitArmed = true;
    lastHitTime = msTicks - PLAYER_HIT_COOLDOWN;
    gameStats.weakHits = 0;
    gameStats.strongHits = 0;
    gameStats.battleTime = 0;
    gameStats.score = 0;

    battleStartTime = 0;
    detectCount = 0;
}


// Change Game Mode
static void Game_setMode(Mode_t mode)
{
    if (gameMode == mode)
        return;

    gameMode = mode;
    modeStartTime = msTicks;
    detectCount = 0;
}


// Game Initialization
void Game_init(void)
{
    gameMode = MODE_OFF;

    powerState = false;
    waitForRelease = false;
    detectCount = 0;

    modeStartTime = msTicks;

    Game_resetRound();
}


// Apply power and grip together to avoid intermediate mode changes.
void Game_setInputs(bool power, bool grip)
{
    powerState = power;

    // Once activated, grip release cannot cancel an encounter.
    if (gameMode >= MODE_PLAY && gameMode <= MODE_DEFEAT)
    {
        if (!power)
        {
            Game_resetRound();
            waitForRelease = grip;
            Game_setMode(MODE_OFF);
        }
        return;
    }

    // After shutdown while gripping, release before rearming.
    if (waitForRelease)
    {
        if (!grip && !power) waitForRelease = false;
        return;
    }

    if (!grip) Game_setMode(MODE_OFF);
    else if (!power) Game_setMode(MODE_READY);
    else Game_setMode(MODE_PLAY);
}


// Enemy Detection
void Game_onDistance(float distance, bool valid)
{
    // Detect enemies only in play mode
    if (gameMode != MODE_PLAY)
        return;

    // Reject invalid distance measurements
    if (!valid || !isfinite(distance) ||
        distance < ULTRASONIC_MIN_DIST || distance > ULTRASONIC_MAX_DIST)
    {
        detectCount = 0;
        return;
    }

    // Check consecutive close-range measurements
    if (distance <= ENEMY_DETECT_DISTANCE)
    {
        if (detectCount < ENEMY_DETECT_COUNT)
            detectCount++;
    }
    else
    {
        detectCount = 0;
    }

    // Start a new encounter
    if (detectCount >= ENEMY_DETECT_COUNT)
    {
        Game_resetRound();
        Game_setMode(MODE_DETECTION);
    }
}


// Attack Processing
uint32_t Game_attack(Attack_t attack)
{
    uint32_t damage = 0;
    uint32_t actualDamage = 0;

    // Accept attacks only during battle
    if (gameMode != MODE_BATTLE ||
        !powerState)
    {
        return 0;
    }

    // Determine attack damage
    switch (attack)
    {
        case WEAK_ATTACK:

            damage = WEAK_DAMAGE;
            gameStats.weakHits++;
            break;

        case STRONG_ATTACK:

            damage = STRONG_DAMAGE;
            gameStats.strongHits++;
            break;

        default:

            return 0;
    }

    // Limit damage to the remaining HP
    actualDamage = damage;

    if (actualDamage > gameStats.enemyHP)
        actualDamage = gameStats.enemyHP;

    // Update enemy HP and score
    gameStats.enemyHP -= actualDamage;
    gameStats.score += actualDamage;

    // Check victory condition
    if (gameStats.enemyHP == 0)
    {
        gameStats.battleTime = msTicks - battleStartTime;

        Game_setMode(MODE_CLEAR);
    }

    // Return actual HP decrease (including the final hit).
    return actualDamage;
}


// Player Damage: valid close-range contact during battle only.
uint32_t Game_takeHit(float distance, bool valid)
{
    if (gameMode != MODE_BATTLE || !powerState)
        return 0;

    // Invalid echoes (including <2 cm) cannot cause damage or rearm.
    if (!valid || !isfinite(distance) ||
        distance < ULTRASONIC_MIN_DIST || distance > ULTRASONIC_MAX_DIST)
        return 0;

    // A new approach requires a valid retreat beyond 6 cm.
    if (distance > PLAYER_REARM_DISTANCE)
    {
        hitArmed = true;
        return 0;
    }

    if (!hitArmed || distance > PLAYER_HIT_DISTANCE ||
        (uint32_t)(msTicks - lastHitTime) < PLAYER_HIT_COOLDOWN)
        return 0;

    hitArmed = false;
    lastHitTime = msTicks;
    uint32_t damage = PLAYER_HIT_DAMAGE;
    if (damage > gameStats.playerHP)
        damage = gameStats.playerHP;
    gameStats.playerHP -= damage;
    gameStats.playerHits++;

    if (gameStats.playerHP == 0)
    {
        gameStats.battleTime = msTicks - battleStartTime;
        Game_setMode(MODE_DEFEAT);
    }
    return damage;
}


// Game FSM Update
void Game_update(void)
{
    uint32_t currentTime = msTicks;

    switch (gameMode)
    {
        case MODE_OFF:
        case MODE_READY:
        case MODE_PLAY:

            break;


        case MODE_DETECTION:

            // Start battle after the detection interval
            if ((currentTime - modeStartTime)
                >= DETECTION_TIME)
            {
                battleStartTime = currentTime;
                hitArmed = true;
                lastHitTime = currentTime - PLAYER_HIT_COOLDOWN;

                Game_setMode(MODE_BATTLE);
            }

            break;


        case MODE_BATTLE:

            // Update elapsed battle time
            gameStats.battleTime =
                currentTime - battleStartTime;

            break;


        case MODE_CLEAR:

            // Return to play mode after victory
            if ((currentTime - modeStartTime)
                >= CLEAR_TIME)
            {
                Game_setMode(MODE_PLAY);
            }

            break;


        case MODE_DEFEAT:

            // Latch GAME OVER until the power button is turned off.
            break;

        default:

            Game_init();
            break;
    }
}


// Get Current Game Mode
Mode_t Game_getMode(void)
{
    return gameMode;
}


// Get Remaining Enemy HP
uint32_t Game_getHP(void)
{
    return gameStats.enemyHP;
}


uint32_t Game_getPlayerHP(void)
{
    return gameStats.playerHP;
}


// Get Game Statistics
GameStats_t Game_getStats(void)
{
    GameStats_t stats = gameStats;

    // Return the current battle time
    if (gameMode == MODE_BATTLE)
    {
        stats.battleTime = msTicks - battleStartTime;
    }

    return stats;
}


// Get Game Mode Name
const char *Game_getModeName(void)
{
    switch (gameMode)
    {
        case MODE_OFF:
            return "OFF";

        case MODE_READY:
            return "READY";

        case MODE_PLAY:
            return "PLAY";

        case MODE_DETECTION:
            return "DETECTION";

        case MODE_BATTLE:
            return "BATTLE";

        case MODE_CLEAR:
            return "CLEAR";

        case MODE_DEFEAT:

            return "DEFEAT";

        default:
            return "OFF";
    }
}
