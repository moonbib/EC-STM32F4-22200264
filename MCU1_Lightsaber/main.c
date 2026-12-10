/*----------------------------------------------------------------\
@ Embedded Controller by Young-Keun Kim - Handong Global University
Author           : [Yejun Lee, Jueon Moon]
Created          : 09-12-2026
Modified         : 09-12-2026
Language/ver     : C in VS Code

Description      : Jedi Simulator - MCU1 Lightsaber Controller

                   Controls power, grip detection, attack detection,
                   LED effects, vibration, sound, and MCU communication.
/----------------------------------------------------------------*/

#include "ecSTM32F4v2.h"

// Communication Parameters
#define STATE_TX_PERIOD        200
#define LINK_TIMEOUT           750
#define HIT_RESPONSE_TIMEOUT   500
#define MOTOR_SETTLING_TIME    50

// Global Variables
static bool powerState = false;
static bool gripState = false;

static bool gyroReady = false;
static bool modeValid = false;

static Mode_t remoteMode = MODE_OFF;
static Mode_t currentMode = MODE_OFF;

static Attack_t pendingAttack = NO_ATTACK;

// Timing Variables
static uint32_t lastStateTx = 0;
static uint32_t lastModeRx = 0;
static uint32_t lastGyroSample = 0;
static uint32_t lastMotorActive = 0;
static uint32_t attackSentTime = 0;

// Function Prototypes
static void setup(void);

static void sendState(void);
static void updateInput(void);
static void updateCommunication(void);

static bool decodeMode(const char *message, Mode_t *mode);
static void processMessages(void);
static void processHit(const char *message);

static void updateMode(void);
static void updateAttack(void);


// Main Function
int main(void)
{
    setup();

    while (1)
    {
        // Update power and grip states
        updateInput();

        // Update communication timeout and heartbeat
        updateCommunication();

        // Process received messages
        processMessages();

        // Update vibration motor
        if (Motor_isRunning())
            lastMotorActive = msTicks;

        Motor_update();

        // Update local game mode
        updateMode();

        // Detect attack motion
        updateAttack();

        // Update output devices
        WS2812_update(currentMode);
        Sound_update();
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

    printf("\r\nMCU1 - Lightsaber Controller\r\n");

    // Initialize vibration motor
    Motor_init();
    Motor_stop();

    // Initialize LED strip
    if (WS2812_init())
    {
        // Clear LED strip before sensor calibration
        uint32_t startTime = msTicks;

        while ((msTicks - startTime) < 25)
        {
            WS2812_update(MODE_OFF);
        }

        printf("WS2812 Initialized\r\n");
    }
    else
    {
        printf("WS2812 Initialization Failed\r\n");
    }

    // Initialize and calibrate gyroscope
    printf("Keep the lightsaber stationary.\r\n");

    gyroReady = MPU6050_init();

    if (gyroReady)
    {
        gyroReady = MPU6050_calibrate();
    }

    if (gyroReady)
    {
        printf("MPU6050 Calibration Complete\r\n");
    }
    else
    {
        printf("MPU6050 Initialization Failed\r\n");
    }

    // Initialize sound module
    if (Sound_init())
    {
        Sound_stop();
        Sound_update();

        printf("DFPlayer Initialized\r\n");
    }
    else
    {
        printf("DFPlayer Initialization Failed\r\n");
    }

    // Initialize input devices
    Button_init();
    FSR_init();

    // Initialize attack detection
    Attack_init();

    // Initialize MCU communication
    Protocol_init();

    // Initialize timing variables
    lastGyroSample = msTicks;
    lastMotorActive = msTicks - MOTOR_SETTLING_TIME;

    // Initialize local states
    powerState = false;
    gripState = false;

    modeValid = false;
    remoteMode = MODE_OFF;
    currentMode = MODE_OFF;

    pendingAttack = NO_ATTACK;

    // Send initial system state
    sendState();

    printf("MCU1 Initialization Complete\r\n");
}


// Transmit Power and Grip States
static void sendState(void)
{
    if (!powerState)
    {
        Protocol_send("STATE,0,0");
    }
    else if (gripState)
    {
        Protocol_send("STATE,1,1");
    }
    else
    {
        Protocol_send("STATE,1,0");
    }

    lastStateTx = msTicks;
}


// Update Input Devices
static void updateInput(void)
{
    // Update button and FSR measurements
    Button_update();
    FSR_update();

    bool newPower = Button_getPower();

    // Disable effective grip while powered off
    bool newGrip = newPower && FSR_isGripped();

    // Detect input state changes
    if (newPower != powerState ||
        newGrip != gripState)
    {
        powerState = newPower;
        gripState = newGrip;

        // Wait for updated mode from MCU2
        modeValid = false;
        remoteMode = MODE_OFF;

        // Cancel the current attack
        pendingAttack = NO_ATTACK;
        Attack_reset();

        // Apply safe local mode
        updateMode();

        // Synchronize input states with MCU2
        sendState();
    }
}


// Update Communication Status
static void updateCommunication(void)
{
    uint32_t currentTime = msTicks;

    // Detect communication loss
    if (modeValid &&
        (currentTime - lastModeRx) >= LINK_TIMEOUT)
    {
        modeValid = false;
        remoteMode = MODE_OFF;

        pendingAttack = NO_ATTACK;

        Attack_reset();
        updateMode();
    }

    // Cancel an unanswered attack
    if (pendingAttack != NO_ATTACK &&
        (currentTime - attackSentTime)
        >= HIT_RESPONSE_TIMEOUT)
    {
        pendingAttack = NO_ATTACK;
        Attack_reset();
    }

    // Transmit periodic state information
    if ((currentTime - lastStateTx) >= STATE_TX_PERIOD)
    {
        sendState();
    }
}


// Decode Received Mode
static bool decodeMode(const char *message, Mode_t *mode)
{
    if (strcmp(message, "MODE,OFF") == 0)
    {
        *mode = MODE_OFF;
    }
    else if (strcmp(message, "MODE,READY") == 0)
    {
        *mode = MODE_READY;
    }
    else if (strcmp(message, "MODE,PLAY") == 0)
    {
        *mode = MODE_PLAY;
    }
    else if (strcmp(message, "MODE,DETECTION") == 0)
    {
        *mode = MODE_DETECTION;
    }
    else if (strcmp(message, "MODE,BATTLE") == 0)
    {
        *mode = MODE_BATTLE;
    }
    else if (strcmp(message, "MODE,CLEAR") == 0)
    {
        *mode = MODE_CLEAR;
    }
    else
    {
        return false;
    }

    return true;
}


// Process Received Messages
static void processMessages(void)
{
    char message[PROTOCOL_MAX_LEN];
    Mode_t receivedMode;

    // Process queued messages
    for (uint32_t i = 0; i < PROTOCOL_QUEUE_SIZE; i++)
    {
        if (!Protocol_read(message))
            break;

        // Process game mode messages
        if (decodeMode(message, &receivedMode))
        {
            remoteMode = receivedMode;
            modeValid = true;
            lastModeRx = msTicks;

            updateMode();
        }

        // Process accepted attack messages
        else if (strncmp(message, "HIT,", 4) == 0)
        {
            processHit(message);
        }
    }
}


// Process Attack Feedback
static void processHit(const char *message)
{
    unsigned long damage = 0;
    unsigned long hp = 0;
    char extra;

    // Check local attack conditions
    if (!powerState ||
        !gripState ||
        !modeValid ||
        currentMode != MODE_BATTLE ||
        pendingAttack == NO_ATTACK)
    {
        return;
    }

    // Reject expired attack responses
    if ((msTicks - attackSentTime) >= HIT_RESPONSE_TIMEOUT)
    {
        pendingAttack = NO_ATTACK;
        Attack_reset();

        return;
    }

    // Decode damage and remaining HP
    if (sscanf(message, "HIT,%lu,%lu%c",
               &damage, &hp, &extra) != 2)
    {
        return;
    }

    // Validate received HP
    if (hp >= MAX_HP)
        return;

    // Weak attack feedback
    if (pendingAttack == WEAK_ATTACK &&
        damage == WEAK_DAMAGE)
    {
        Motor_start(MOTOR_WEAK_DUTY,
                    MOTOR_WEAK_TIME);

        Sound_play(SOUND_WEAK);
    }

    // Strong attack feedback
    else if (pendingAttack == STRONG_ATTACK &&
             damage == STRONG_DAMAGE)
    {
        Motor_start(MOTOR_STRONG_DUTY,
                    MOTOR_STRONG_TIME);

        Sound_play(SOUND_STRONG);
    }
    else
    {
        return;
    }

    // Reset attack detection during vibration
    lastMotorActive = msTicks;

    pendingAttack = NO_ATTACK;
    Attack_reset();
}


// Update Local Game Mode
static void updateMode(void)
{
    Mode_t nextMode;

    // Apply local safety conditions
    if (!powerState ||
        !modeValid ||
        remoteMode == MODE_OFF)
    {
        nextMode = MODE_OFF;
    }
    else if (!gripState)
    {
        nextMode = MODE_READY;
    }
    else
    {
        nextMode = remoteMode;
    }

    // Ignore unchanged modes
    if (nextMode == currentMode)
        return;

    Mode_t previousMode = currentMode;

    currentMode = nextMode;

    // Reset attack detection on mode changes
    Attack_reset();

    if (currentMode != MODE_BATTLE)
    {
        pendingAttack = NO_ATTACK;
    }

    // Execute mode entry actions
    switch (currentMode)
    {
        case MODE_OFF:
        case MODE_READY:

            Motor_stop();
            Sound_stop();

            break;


        case MODE_PLAY:

            // Play ignition sound only on activation
            if (previousMode == MODE_OFF ||
                previousMode == MODE_READY)
            {
                Sound_play(SOUND_IGNITION);
            }

            break;


        case MODE_DETECTION:

            Sound_play(SOUND_DETECTION);

            break;


        case MODE_BATTLE:

            break;


        case MODE_CLEAR:

            // Prioritize victory sound
            Sound_play(SOUND_CLEAR);

            break;


        default:

            Motor_stop();
            Sound_stop();

            break;
    }
}


// Update Attack Detection
static void updateAttack(void)
{
    uint32_t currentTime = msTicks;

    // Check attack enable conditions
    bool attackEnabled =
        powerState &&
        gripState &&
        modeValid &&
        gyroReady &&
        currentMode == MODE_BATTLE &&
        !Motor_isRunning() &&
        pendingAttack == NO_ATTACK &&
        (currentTime - lastMotorActive)
        >= MOTOR_SETTLING_TIME;

    // Disable attack detection when unavailable
    if (!attackEnabled)
    {
        Attack_reset();
        return;
    }

    // Check sensor sampling interval
    if ((currentTime - lastGyroSample) < SENSOR_PERIOD)
        return;

    lastGyroSample = currentTime;

    // Read gyroscope data
    GyroData_t gyro;

    if (!MPU6050_readGyro(&gyro))
    {
        Attack_reset();
        return;
    }

    // Calculate angular velocity magnitude
    float magnitude = MPU6050_getMagnitude(gyro);

    // Detect and classify attack motion
    Attack_t attack = Attack_update(magnitude);

    // Transmit attack information
    if (attack == WEAK_ATTACK)
    {
        pendingAttack = WEAK_ATTACK;
        attackSentTime = msTicks;

        Protocol_send("ATTACK,WEAK");
    }
    else if (attack == STRONG_ATTACK)
    {
        pendingAttack = STRONG_ATTACK;
        attackSentTime = msTicks;

        Protocol_send("ATTACK,STRONG");
    }
}