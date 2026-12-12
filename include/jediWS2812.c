/*----------------------------------------------------------------\
@ Embedded Controller by Young-Keun Kim - Handong Global University
Author           : [Yejun Lee, Jueon Moon]
Created          : 07-12-2026
Modified         : 12-12-2026
Language/ver     : C in VS Code

Description      : Jedi Simulator - WS2812 LED Library

                   Implements PWM data encoding, DMA transfer,
                   and mode-based LED control.
/----------------------------------------------------------------*/

#include "jediWS2812.h"

// DMA Definitions
#define WS2812_DMA_ERRORS  (DMA_LISR_TEIF2  | \
                            DMA_LISR_DMEIF2 | \
                            DMA_LISR_FEIF2)

#define WS2812_DMA_CLEAR   (DMA_LIFCR_CTCIF2  | \
                            DMA_LIFCR_CHTIF2  | \
                            DMA_LIFCR_CTEIF2  | \
                            DMA_LIFCR_CDMEIF2 | \
                            DMA_LIFCR_CFEIF2)


// Global Variables
static uint16_t pwmBuffer[WS2812_BUFFER_SIZE];

static bool dmaBusy = false;
static bool ledReady = false;
static bool colorValid = false;

static uint32_t lastColor = 0;
static uint32_t transferStartTime = 0;
static uint32_t lastEndTime = 0;

static Mode_t lastMode = MODE_OFF;
static uint32_t modeStartTime = 0;


// Disable DMA Stream
static bool WS2812_disableDMA(void)
{
    uint32_t timeout = 100000;

    // Disable DMA requests
    TIM3->DIER &= ~TIM_DIER_UDE;

    // Disable DMA stream
    DMA1_Stream2->CR &= ~DMA_SxCR_EN;

    while (DMA1_Stream2->CR & DMA_SxCR_EN)
    {
        if (--timeout == 0)
            return false;
    }

    return true;
}


// WS2812 Initialization
bool WS2812_init(void)
{
    ledReady = false;

    // Enable TIM4 and DMA1 clocks
    RCC->APB1ENR |= RCC_APB1ENR_TIM3EN;
    RCC->AHB1ENR |= RCC_AHB1ENR_DMA1EN;

    (void)RCC->APB1ENR;
    (void)RCC->AHB1ENR;

    // Reset TIM4
    RCC->APB1RSTR |= RCC_APB1RSTR_TIM3RST;
    RCC->APB1RSTR &= ~RCC_APB1RSTR_TIM3RST;

    // Disable DMA before configuration
    if (!WS2812_disableDMA())
        return false;

    // Configure TIM4 for 800 kHz PWM
    TIM3->PSC = WS2812_PSC;
    TIM3->ARR = WS2812_ARR;
    TIM3->CCR2 = 0;

    // Configure PWM mode 1 and preload
    TIM3->CCMR1 = TIM_CCMR1_OC2M_1 |
                  TIM_CCMR1_OC2M_2 |
                  TIM_CCMR1_OC2PE;

    // Enable auto-reload preload
    TIM3->CR1 = TIM_CR1_ARPE;

    // Enable Channel 1 output
    TIM3->CCER = TIM_CCER_CC2E;

    // Apply initial timer settings
    TIM3->EGR = TIM_EGR_UG;
    TIM3->SR = 0;

    // Configure PB6 as TIM4_CH1, AF2
    GPIO_init(WS2812_PIN, AF);
    GPIO_otype(WS2812_PIN, PUSH_PULL);
    GPIO_ospeed(WS2812_PIN, HIGH_SPEED);
    GPIO_pupd(WS2812_PIN, NO_PUPD);

    GPIOB->AFR[0] &= ~(0xFUL << (5 * 4));
    GPIOB->AFR[0] |=  (2UL   << (5 * 4));

    // Configure DMA1 Stream 6, Channel 2
    DMA1_Stream2->CR =
        (5U << 25) |
        DMA_SxCR_DIR_0   |
        DMA_SxCR_MINC    |
        DMA_SxCR_PSIZE_0 |
        DMA_SxCR_MSIZE_0 |
        DMA_SxCR_PL_1;

    // Configure direct mode
    DMA1_Stream2->FCR = 0;

    // Set peripheral address
    DMA1_Stream2->PAR = (uint32_t)&TIM3->CCR2;

    // Clear DMA interrupt flags
    DMA1->LIFCR = WS2812_DMA_CLEAR;

    // Initialize LED variables
    dmaBusy = false;
    colorValid = false;
    lastColor = 0;

    lastMode = MODE_OFF;
    modeStartTime = msTicks;
    lastEndTime = msTicks;

    // Start timer with zero duty ratio
    TIM3->CR1 |= TIM_CR1_CEN;

    ledReady = true;

    return true;
}


// Encode GRB Data into PWM Buffer
static void WS2812_encode(uint32_t color)
{
    uint32_t index = 0;

    // Encode 24-bit data for each LED
    for (uint32_t led = 0; led < WS2812_LED_COUNT; led++)
    {
        for (int bit = 23; bit >= 0; bit--)
        {
            if (color & (1UL << bit))
                pwmBuffer[index++] = WS2812_BIT_1;
            else
                pwmBuffer[index++] = WS2812_BIT_0;
        }
    }

    // Append reset pulses
    while (index < WS2812_BUFFER_SIZE)
    {
        pwmBuffer[index++] = 0;
    }
}


// Start DMA Transfer
static bool WS2812_startTransfer(uint32_t color)
{
    if (!ledReady || dmaBusy)
        return false;

    // Ensure DMA stream is disabled
    if (!WS2812_disableDMA())
    {
        ledReady = false;
        return false;
    }

    // Prepare PWM data
    WS2812_encode(color);

    // Clear previous DMA flags
    DMA1->LIFCR = WS2812_DMA_CLEAR;

    // Set memory address and transfer count
    DMA1_Stream2->M0AR = (uint32_t)pwmBuffer;
    DMA1_Stream2->NDTR = WS2812_BUFFER_SIZE;

    // Save transfer state
    transferStartTime = msTicks;
    lastColor = color;
    colorValid = true;
    dmaBusy = true;

    // Ensure buffer writes are completed
    __DMB();

    // Enable DMA stream
    DMA1_Stream2->CR |= DMA_SxCR_EN;

    // Enable TIM4 update DMA requests
    TIM3->DIER |= TIM_DIER_UDE;

    return true;
}


// Finish DMA Transfer
static void WS2812_finishTransfer(bool success)
{
    // Disable DMA requests and stream
    if (!WS2812_disableDMA())
    {
        ledReady = false;
        success = false;
    }

    // Keep data output LOW
    TIM3->CCR2 = 0;
    TIM3->EGR = TIM_EGR_UG;
    TIM3->SR = 0;

    // Clear DMA flags
    DMA1->LIFCR = WS2812_DMA_CLEAR;

    // Update transfer state
    dmaBusy = false;
    lastEndTime = msTicks;

    // Allow retransmission after an error
    if (!success)
        colorValid = false;
}


// Convert RGB to GRB
static uint32_t WS2812_color(uint8_t red,
                             uint8_t green,
                             uint8_t blue)
{
    return ((uint32_t)green << 16) |
           ((uint32_t)red   << 8)  |
           ((uint32_t)blue);
}


// Update LED Mode
void WS2812_update(Mode_t mode)
{
    if (!ledReady)
        return;

    uint32_t currentTime = msTicks;
    uint32_t color = 0;

    // Detect mode changes
    if (mode != lastMode)
    {
        lastMode = mode;
        modeStartTime = currentTime;
    }

    // Check DMA transfer status
    if (dmaBusy)
    {
        uint32_t status = DMA1->LISR;

        if (status & WS2812_DMA_ERRORS)
        {
            WS2812_finishTransfer(false);
        }
        else if (status & DMA_LISR_TCIF2)
        {
            WS2812_finishTransfer(true);
        }
        else if ((currentTime - transferStartTime)
                  >= WS2812_DMA_TIMEOUT)
        {
            WS2812_finishTransfer(false);
        }

        return;
    }

    // Maintain reset interval between transfers
    if ((currentTime - lastEndTime) < WS2812_RESET_TIME)
        return;

    // Calculate blink state
    bool blinkOn =
        (((currentTime - modeStartTime) / LED_BLINK_TIME) % 2) == 0;

    // Select LED color according to the game mode
    switch (mode)
    {
        case MODE_OFF:
        case MODE_READY:

            color = WS2812_color(0, 0, 0);
            break;

        case MODE_PLAY:

            color = WS2812_color(0, WS2812_BRIGHTNESS, 0);
            break;

        case MODE_DETECTION:

            if (blinkOn)
                color = WS2812_color(WS2812_BRIGHTNESS, 0, 0);
            else
                color = WS2812_color(0, 0, 0);

            break;

        case MODE_BATTLE:

            color = WS2812_color(0, 0, WS2812_BRIGHTNESS);
            break;

        case MODE_CLEAR:

            if (blinkOn)
                color = WS2812_color(0, 0, WS2812_BRIGHTNESS);
            else
                color = WS2812_color(0, 0, 0);

            break;

        case MODE_DEFEAT:

            // Solid red distinguishes defeat from the blinking alert.
            color = WS2812_color(WS2812_BRIGHTNESS, 0, 0);
            break;

        default:

            color = WS2812_color(0, 0, 0);
            break;
    }

    // Transmit only when the color changes
    if (!colorValid || color != lastColor)
    {
        WS2812_startTransfer(color);
    }
}


// Check DMA Transfer State
bool WS2812_isBusy(void)
{
    return dmaBusy;
}


// Check LED Driver State
bool WS2812_isReady(void)
{
    return ledReady;
}