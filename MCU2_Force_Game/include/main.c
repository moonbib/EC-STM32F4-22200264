/*----------------------------------------------------------------\
@ Embedded Controller by Young-Keun Kim - Handong Global University
Author           : [Yejun Lee, Jueon Moon]
Created          : 09-12-2026
Modified         : 09-12-2026
Language/ver     : C in VS Code

Description      : Jedi Simulator - MCU2 Game Controller

                   Controls enemy detection, game states,
                   damage calculation, vibration feedback,
                   and Bluetooth terminal communication.
/----------------------------------------------------------------*/

#include "../Final/include_Final/ecSTM32F4v2.h"

// Communication Parameters
#define LINK_TIMEOUT    750

// Global Variables
static bool linkConnected = false;

static Mode_t previousMode = MODE_OFF;

// Timing Variables
static uint32_t lastStateRx = 0;
static uint32_t lastHitTime = 0;

static bool hitAccepted = false;

// Function Prototypes
static void setup(void);

static void sendMode(void);
static void sendHit(uint32_t damage, uint32_t hp);

static void processMessages(void);
static bool processState(const char *message);
static void processAttack(Attack_t attack);

static void updateCommunication(void);
static void updateUltrasonic(void);
static bool updateMode(void);


// Main Function
int main(void)
{
    setup();

    while (1)
    {
        // Check communication timeout
        updateCommunication();

        // Process received messages
        processMessages();

        // Update enemy distance
        updateUltrasonic();

        // Update game FSM
        Game_update();

        // Process mode changes
        updateMode();

        // Update vibration motor
        Motor_update();

        // Transmit Bluetooth messages
        Terminal_update();
    }
}


// System Initialization
static void setup(void)
{
    // Initialize system clock and SysTick
    MCU_init();

    // Initialize USB debug communication
    USART_init(USART2, PA_2, PA_3, 115200);

    USART2->CR1 &= ~(USART_CR1_RXNEIE | USART_CR1_RE);

    NVIC_DisableIRQ(USART2_IRQn);
    NVIC_ClearPendingIRQ(USART2_IRQn);

    printf("\r\nMCU2 - Force & Game Controller\r\n");

    // Initialize vibration motor
    Motor_init();
    Motor_stop();

    // Initialize ultrasonic sensor
    Ultrasonic_init();

    printf("Ultrasonic Initialized\r\n");

    // Initialize game controller
    Game_init();

    // Initialize Bluetooth terminal
    Terminal_init();

    printf("Bluetooth Terminal Initialized\r\n");

    // Initialize MCU communication
    Protocol_init();

    // Initialize communication state
    linkConnected = false;
    lastStateRx = msTicks;

    // Initialize attack timing
    hitAccepted = false;
    lastHitTime = 0;

    // Initialize game mode
    previousMode = Game_getMode();

    printf("MCU2 Initialization Complete\r\n");
}


// Transmit Current Game Mode
static void sendMode(void)
{
    char message[PROTOCOL_MAX_LEN];

    snprintf(message, sizeof(message),
             "MODE,%s",
             Game_getModeName());

    Protocol_send(message);
}


// Transmit Accepted Attack Information
static void sendHit(uint32_t damage, uint32_t hp)
{
    char message[PROTOCOL_MAX_LEN];

    snprintf(message, sizeof(message),
             "HIT,%lu,%lu",
             (unsigned long)damage,
             (unsigned long)hp);

    Protocol_send(message);
}


// Process Received Messages
static void processMessages(void)
{
    char message[PROTOCOL_MAX_LEN];

    // Process queued messages
    for (uint32_t i = 0; i < PROTOCOL_QUEUE_SIZE; i++)
    {
        if (!Protocol_read(message))
            break;

        // Process power and grip states
        if (strncmp(message, "STATE,", 6) == 0)
        {
            processState(message);
        }

        // Process weak attack
        else if (strcmp(message, "ATTACK,WEAK") == 0)
        {
            processAttack(WEAK_ATTACK);
        }

        // Process strong attack
        else if (strcmp(message, "ATTACK,STRONG") == 0)
        {
            processAttack(STRONG_ATTACK);
        }
    }
}


// Process Power and Grip States
static bool processState(const char *message)
{
    bool power;
    bool grip;

    // Decode system state
    if (strcmp(message, "STATE,0,0") == 0)
    {
        power = false;
        grip = false;
    }
    else if (strcmp(message, "STATE,1,0") == 0)
    {
        power = true;
        grip = false;
    }
    else if (strcmp(message, "STATE,1,1") == 0)
    {
        power = true;
        grip = true;
    }
    else
    {
        return false;
    }

    // Display connection status
    if (!linkConnected)
    {
        Terminal_write("\r\n[LINK] MCU1 Connected\r\n");
    }

    // Refresh communication status
    linkConnected = true;
    lastStateRx = msTicks;

    // Update power and grip states
    if (!power)
    {
        Game_setPower(false);
        Game_setGrip(false);
    }
    else
    {
        Game_setGrip(grip);
        Game_setPower(true);
    }

    // Synchronize game mode
    if (!updateMode())
    {
        sendMode();
    }

    return true;
}


// Process Attack Message
static void processAttack(Attack_t attack)
{
    uint32_t currentTime = msTicks;

    // Check communication and game state
    if (!linkConnected ||
        Game_getMode() != MODE_BATTLE ||
        (currentTime - lastStateRx) >= LINK_TIMEOUT)
    {
        return;
    }

    // Reject attacks during cooldown
    if (hitAccepted &&
        (currentTime - lastHitTime) < ATTACK_COOLDOWN)
    {
        return;
    }

    // Save enemy HP before attack
    uint32_t previousHP = Game_getHP();

    // Process attack damage
    uint32_t damage = Game_attack(attack);

    // Reject invalid attacks
    if (damage == 0)
        return;

    // Update attack timing
    lastHitTime = msTicks;
    hitAccepted = true;

    // Calculate remaining HP and actual damage
    uint32_t hp = Game_getHP();
    uint32_t actualDamage = previousHP - hp;

    // Send nominal damage to MCU1
    sendHit(damage, hp);

    // Display actual damage on terminal
    Terminal_showHit(attack, actualDamage, hp);

    // Process victory after sending HIT
    updateMode();
}


// Update Communication Status
static void updateCommunication(void)
{
    if (!linkConnected)
        return;

    // Detect communication timeout
    if ((msTicks - lastStateRx) >= LINK_TIMEOUT)
    {
        linkConnected = false;
        hitAccepted = false;

        // Cancel the current game
        Game_setPower(false);
        Game_setGrip(false);

        // Stop vibration feedback
        Motor_stop();

        // Display communication error
        Terminal_write(
            "\r\n[WARNING] MCU1 Connection Lost\r\n"
            "Game Cancelled.\r\n"
        );

        // Update safe game mode
        updateMode();
    }
}


// Update Ultrasonic Measurement
static void updateUltrasonic(void)
{
    // Check for a new distance measurement
    if (Ultrasonic_update())
    {
        // Process distance only when connected
        if (linkConnected)
        {
            Game_onDistance(
                Ultrasonic_getDistance(),
                Ultrasonic_isValid()
            );
        }
    }
}


// Process Game Mode Changes
static bool updateMode(void)
{
    Mode_t currentMode = Game_getMode();

    // Ignore unchanged modes
    if (currentMode == previousMode)
        return false;

    Mode_t oldMode = previousMode;

    previousMode = currentMode;

    // Synchronize mode with MCU1
    sendMode();

    // Display current game mode
    if (oldMode == MODE_CLEAR &&
        currentMode == MODE_PLAY)
    {
        Terminal_write(
            "\r\n[MODE] PLAY\r\n"
            "Searching for next enemy...\r\n"
        );
    }
    else
    {
        Terminal_showMode(currentMode);
    }

    // Execute mode entry actions
    switch (currentMode)
    {
        case MODE_OFF:
        case MODE_READY:

            Motor_stop();
            hitAccepted = false;

            break;


        case MODE_PLAY:

            Motor_stop();
            hitAccepted = false;

            break;


        case MODE_DETECTION:

            // Start enemy detection vibration
            Motor_start(MOTOR_DETECTION_DUTY,
                        MOTOR_DETECTION_TIME);

            break;


        case MODE_BATTLE:

            // Stop detection vibration
            Motor_stop();

            // Reset attack cooldown
            hitAccepted = false;

            break;


        case MODE_CLEAR:

            Motor_stop();

            // Display final battle results
            Terminal_showClear(Game_getStats());

            break;


        default:

            Motor_stop();

            break;
    }

    return true;
}