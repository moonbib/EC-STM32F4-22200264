/*----------------------------------------------------------------\
@ Embedded Controller by Young-Keun Kim - Handong Global University
Author           : [Yejun Lee, Jueon Moon]
Created          : 12-12-2026
Modified         : 12-12-2026
Language/ver     : C in VS Code
Description      : Jedi Simulator - Full FSM + Dual HP, Lightsaber MCU
/----------------------------------------------------------------*/

#include "jediSTM32F4.h"

#define STATE_PERIOD        100U
#define LINK_TIMEOUT        750U
#define MOTOR_SETTLE_MS      50U
#define DF_BAUD             9600U
#define DF_COMMAND_GAP      100U
#define SOUND_FOLDER        1U
#define INITIAL_VOLUME      10U
#define WEAK_VOLUME          8U
#define STRONG_VOLUME       15U
#define AUDIO_WEAK          3U
#define AUDIO_STRONG        4U

#if INITIAL_VOLUME > 30 || WEAK_VOLUME > 30 || STRONG_VOLUME > 30
#error DFPlayer volume must be in the range 0 to 30
#endif

static Mode_t mode = MODE_OFF;
static bool linkAlive, stopPending;
static uint32_t lastModeTime, lastStateTime, lastSampleTime, sequence;
static uint32_t battleEntryTime;
static uint8_t pendingEffect, currentVolume = INITIAL_VOLUME;
static GyroData_t gyro;
static char rxMessage[PROTOCOL_MAX_LEN], txMessage[PROTOCOL_MAX_LEN];
static uint8_t dfPacket[10], dfIndex = 10;
static uint32_t dfLastCommand;

static void DF_UART_init(void)
{
    // Use PA11 TX, exactly as in the standalone audio test.
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOAEN;
    RCC->APB2ENR |= RCC_APB2ENR_USART6EN;
    (void)RCC->AHB1ENR;
    (void)RCC->APB2ENR;

    GPIOA->MODER &= ~(3U << 22);
    GPIOA->MODER |=  (2U << 22);
    GPIOA->AFR[1] &= ~(0xFU << 12);
    GPIOA->AFR[1] |=  (8U << 12);
    GPIOA->OTYPER &= ~(1U << 11);
    GPIOA->PUPDR &= ~(3U << 22);

    SystemCoreClockUpdate();
    uint32_t ppre2 = (RCC->CFGR >> 13) & 7U;
    uint32_t divisor = (ppre2 < 4U) ? 1U : (1U << (ppre2 - 3U));
    uint32_t apb2Clock = SystemCoreClock / divisor;

    USART6->CR1 = 0;
    USART6->CR2 = 0;
    USART6->CR3 = 0;
    USART6->BRR = (apb2Clock + DF_BAUD / 2U) / DF_BAUD;
    USART6->CR1 = USART_CR1_TE | USART_CR1_UE;
    NVIC_DisableIRQ(USART6_IRQn);
    NVIC_ClearPendingIRQ(USART6_IRQn);
}

static bool DF_ready(void)
{
    return dfIndex == sizeof(dfPacket) &&
           (USART6->SR & USART_SR_TC) &&
           (uint32_t)(msTicks - dfLastCommand) >= DF_COMMAND_GAP;
}

static void DF_start(uint8_t cmd, uint16_t param)
{
    // Caller must check DF_ready() first.
    dfPacket[0] = 0x7E;
    dfPacket[1] = 0xFF;
    dfPacket[2] = 0x06;
    dfPacket[3] = cmd;
    dfPacket[4] = 0x00;
    dfPacket[5] = (uint8_t)(param >> 8);
    dfPacket[6] = (uint8_t)param;
    uint16_t sum = 0;
    for (uint8_t i = 1; i <= 6; i++) sum += dfPacket[i];
    uint16_t checksum = (uint16_t)(0U - sum);
    dfPacket[7] = (uint8_t)(checksum >> 8);
    dfPacket[8] = (uint8_t)checksum;
    dfPacket[9] = 0xEF;
    dfIndex = 0;
}

static void DF_update(void)
{
    // Never wait for a UART byte during gyro sampling.
    while (dfIndex < sizeof(dfPacket) && (USART6->SR & USART_SR_TXE))
    {
        USART6->DR = dfPacket[dfIndex++];
        if (dfIndex == sizeof(dfPacket)) dfLastCommand = msTicks;
    }
}

static void DF_bootCommand(uint8_t cmd, uint16_t param)
{
    // Blocking is allowed only during startup.
    while (!DF_ready()) DF_update();
    DF_start(cmd, param);
    while (!DF_ready()) DF_update();
}

static void DF_init(void)
{
    DF_UART_init();
    delay_ms(5000);
    DF_bootCommand(0x09, 0x0002); // Select SD card.
    delay_ms(500);
    DF_bootCommand(0x06, INITIAL_VOLUME);
    delay_ms(500);
    DF_bootCommand(0x16, 0);     // Stop previous playback.
}

static void updateAudio(void)
{
    DF_update();
    if (!DF_ready()) return;

    // Shutdown takes priority over attack sound.
    if (stopPending)
    {
        DF_start(0x16, 0);
        stopPending = false;
        return;
    }
    if (!pendingEffect) return;

    uint8_t target = pendingEffect == AUDIO_WEAK ? WEAK_VOLUME : STRONG_VOLUME;
    if (currentVolume != target)
    {
        DF_start(0x06, target);
        currentVolume = target;
        return;
    }
    DF_start(0x0F, ((uint16_t)SOUND_FOLDER << 8) | pendingEffect);
    pendingEffect = 0;
}

static void applyMode(Mode_t next)
{
    if (mode == next) return;
    if (next == MODE_OFF || next == MODE_READY || next == MODE_DEFEAT)
    {
        pendingEffect = 0;
        if (mode >= MODE_PLAY) stopPending = true;
    }
    // Start vibration only on entry to DETECTION, not on heartbeats.
    if (next == MODE_DETECTION)
        Motor_start(MOTOR_DETECTION_DUTY, MOTOR_DETECTION_TIME);
    else
        Motor_stop();

    // Allow mechanical vibration to settle before reading the gyro.
    // Keep the last hit sound when BATTLE changes to CLEAR.
    if (next == MODE_BATTLE)
    {
        battleEntryTime = msTicks;
        lastSampleTime = msTicks;
    }
    mode = next;
}

static void receiveCommands(void)
{
    while (Protocol_read(rxMessage))
    {
        unsigned int value;
        char extra;
        if (sscanf(rxMessage, "MODE,%u%c", &value, &extra) == 1 &&
            value <= MODE_DEFEAT)
        {
            lastModeTime = msTicks;
            linkAlive = true;
            applyMode((Mode_t)value);
        }
        else if (linkAlive && mode == MODE_BATTLE)
        {
            if (strcmp(rxMessage, "SOUND,3") == 0) pendingEffect = AUDIO_WEAK;
            else if (strcmp(rxMessage, "SOUND,4") == 0) pendingEffect = AUDIO_STRONG;
        }
    }
    if (linkAlive && (uint32_t)(msTicks - lastModeTime) >= LINK_TIMEOUT)
    {
        linkAlive = false;
        pendingEffect = 0;
        stopPending = true;
        Motor_stop();
        applyMode(MODE_OFF);
    }
}

static void updateInputs(void)
{
    bool buttonChanged = Button_update();
    bool gripChanged = FSR_update();
    if (!buttonChanged && !gripChanged &&
        (uint32_t)(msTicks - lastStateTime) < STATE_PERIOD) return;

    lastStateTime = msTicks;
    snprintf(txMessage, sizeof(txMessage), "STATE,%u,%u,%u",
             (unsigned)Button_getPower(), (unsigned)FSR_isGripped(),
             (unsigned)FSR_read());
    Protocol_send(txMessage);
}

static void updateGyro(void)
{
    if (!linkAlive || mode != MODE_BATTLE || Motor_isRunning()) return;
    if ((uint32_t)(msTicks - battleEntryTime) < MOTOR_SETTLE_MS) return;
    if ((uint32_t)(msTicks - lastSampleTime) < SENSOR_PERIOD) return;
    lastSampleTime = msTicks;
    sequence++;
    if (!MPU6050_readGyro(&gyro))
    {
        Protocol_send("ERROR,GYRO");
        return;
    }
    float magnitude = MPU6050_getMagnitude(gyro);
    if (!isfinite(magnitude) || magnitude < 0.0f)
    {
        Protocol_send("ERROR,GYRO");
        return;
    }
    int n = snprintf(txMessage, sizeof(txMessage), "GYRO,%lu,%.2f",
                     (unsigned long)sequence, magnitude);
    if (n > 0 && n < (int)sizeof(txMessage)) Protocol_send(txMessage);
}

static void setup(void)
{
    MCU_init();
    Motor_init();
    USART_init(USART2, PA_2, PA_3, 9600);
    USART2->CR1 &= ~(USART_CR1_RXNEIE | USART_CR1_RE);
    NVIC_DisableIRQ(USART2_IRQn);
    NVIC_ClearPendingIRQ(USART2_IRQn);
    printf("\r\n=== MCU1 FULL FSM - LED RESTORED ===\r\n");
    if (!WS2812_init())
    {
        printf("ERROR: WS2812 init failed\r\n");
        while (1) delay_ms(1000);
    }
    WS2812_update(MODE_OFF);
    if (!MPU6050_init())
    {
        printf("ERROR: IMU init failed\r\n");
        MPU6050_printDebug();
        printf("WHO_AM_I = 0x%02X\r\n", (unsigned)MPU6050_getDeviceID());
        while (1) delay_ms(1000);
    }
    DF_init();
    FSR_init();
    Button_init();
    printf("Ready: FSR, button, gyro, LED, audio, motor\r\n");
    Protocol_init();
    lastStateTime = msTicks - STATE_PERIOD;
}

int main(void)
{
    MCU_init();

    USART_init(USART2, PA_2, PA_3, 9600);
    USART2->CR1 &= ~(USART_CR1_RXNEIE | USART_CR1_RE);
    NVIC_DisableIRQ(USART2_IRQn);
    NVIC_ClearPendingIRQ(USART2_IRQn);

    printf("\r\n=== TEST 2: LED DMA DEBUG ===\r\n");

    if (!WS2812_init())
    {
        printf("ERROR: WS2812 init failed\r\n");
        while (1) {}
    }

    // Reset interval 확보
    delay_ms(2);

    // 초록색 LED 데이터 전송 시작
    WS2812_update(MODE_PLAY);

    uint32_t ndtrStart = DMA1_Stream2->NDTR;

    // DMA 전송 완료 대기
    delay_ms(10);

    uint32_t status = DMA1->LISR;

    printf("TIM3 DIER = 0x%08lX\r\n",
           (unsigned long)TIM3->DIER);

    printf("TIM3 CR1 = 0x%08lX\r\n",
           (unsigned long)TIM3->CR1);

    printf("DMA CR = 0x%08lX\r\n",
           (unsigned long)DMA1_Stream2->CR);

    printf("NDTR START = %lu\r\n",
           (unsigned long)ndtrStart);

    printf("NDTR END = %lu\r\n",
           (unsigned long)DMA1_Stream2->NDTR);

    printf("DMA LISR = 0x%08lX\r\n",
           (unsigned long)status);

    printf("DMA TC = %u\r\n",
           (unsigned)((status & DMA_LISR_TCIF2) != 0));

    printf("DMA TE = %u\r\n",
           (unsigned)((status & DMA_LISR_TEIF2) != 0));

    printf("DMA DME = %u\r\n",
           (unsigned)((status & DMA_LISR_DMEIF2) != 0));

    printf("DMA FE = %u\r\n",
           (unsigned)((status & DMA_LISR_FEIF2) != 0));

    printf("LED READY = %u\r\n",
           (unsigned)WS2812_isReady());

    printf("LED BUSY = %u\r\n",
           (unsigned)WS2812_isBusy());

    while (1)
    {
        WS2812_update(MODE_PLAY);
    }
}
