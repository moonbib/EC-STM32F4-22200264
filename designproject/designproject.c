
#include "jediSTM32F4.h"
#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>

// ========================================
// LED Configuration
// ========================================

#define LED_COUNT       144U

#define LED_BRIGHTNESS  50U   // Adjust here
#define MAX_BRIGHTNESS  64U  // Safety limit

#define RESET_SLOTS     320U
#define DMA_SIZE        (LED_COUNT * 24U + 2U * RESET_SLOTS)

// TIM3 Clock: 84 MHz
// PWM Frequency: 800 kHz

#define PWM_ARR         104U
#define PWM_ZERO        29U
#define PWM_ONE         67U

static uint16_t pwmData[DMA_SIZE];

// ========================================
// LED Initialization
// PB5: TIM3_CH2, AF2
// ========================================

static void LED_init_test(void)
{
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOBEN |
                    RCC_AHB1ENR_DMA1EN;

    RCC->APB1ENR |= RCC_APB1ENR_TIM3EN;

    (void)RCC->AHB1ENR;
    (void)RCC->APB1ENR;

    // PB5 Alternate Function Mode
    GPIOB->MODER &= ~(3U << 10);
    GPIOB->MODER |=  (2U << 10);

    // AF2: TIM3_CH2
    GPIOB->AFR[0] &= ~(0xFU << 20);
    GPIOB->AFR[0] |=  (2U << 20);

    GPIOB->OTYPER &= ~(1U << 5);
    GPIOB->OSPEEDR |= (3U << 10);
    GPIOB->PUPDR &= ~(3U << 10);

    // Reset TIM3
    RCC->APB1RSTR |= RCC_APB1RSTR_TIM3RST;
    RCC->APB1RSTR &= ~RCC_APB1RSTR_TIM3RST;

    // Timer Configuration
    TIM3->CR1 = TIM_CR1_ARPE;
    TIM3->PSC = 0;
    TIM3->ARR = PWM_ARR;
    TIM3->CCR2 = 0;

    // PWM Mode 1, Channel 2
    TIM3->CCMR1 =
        (6U << 12) | TIM_CCMR1_OC2PE;

    TIM3->CCER = TIM_CCER_CC2E;

    TIM3->DIER = 0;
    TIM3->EGR = TIM_EGR_UG;
    TIM3->SR = 0;

    // DMA1 Stream2
    DMA1_Stream2->CR &= ~DMA_SxCR_EN;

    while (DMA1_Stream2->CR & DMA_SxCR_EN);

    DMA1->LIFCR = 0x003D0000U;

    // Channel 5
    // Memory-to-peripheral
    // Half-word transfer

    DMA1_Stream2->CR =
        (5U << 25) |
        DMA_SxCR_DIR_0 |
        DMA_SxCR_MINC |
        DMA_SxCR_PSIZE_0 |
        DMA_SxCR_MSIZE_0 |
        DMA_SxCR_PL_1;

    DMA1_Stream2->PAR =
        (uint32_t)&TIM3->CCR2;

    DMA1_Stream2->FCR = 0;
}

// ========================================
// LED Blue Color Output
// ========================================

static bool LED_show_blue(uint8_t brightness)
{
    // Limit maximum brightness
    if (brightness > MAX_BRIGHTNESS)
        brightness = MAX_BRIGHTNESS;

    // WS2812 Color Order: GRB
    uint8_t color[3] = {0, 0, brightness};

    uint32_t index = 0;

    // Initial reset pulse
    for (uint32_t i = 0; i < RESET_SLOTS; i++)
        pwmData[index++] = 0;

    // Generate PWM data
    for (uint16_t i = 0; i < LED_COUNT; i++)
    {
        for (uint8_t ch = 0; ch < 3; ch++)
        {
            for (int bit = 7; bit >= 0; bit--)
            {
                pwmData[index++] =
                    (color[ch] & (1U << bit))
                    ? PWM_ONE : PWM_ZERO;
            }
        }
    }

    // Final reset pulse
    for (uint32_t i = 0; i < RESET_SLOTS; i++)
        pwmData[index++] = 0;

    // Stop Timer and DMA
    TIM3->CR1 &= ~TIM_CR1_CEN;
    TIM3->DIER &= ~TIM_DIER_UDE;

    DMA1_Stream2->CR &= ~DMA_SxCR_EN;

    while (DMA1_Stream2->CR & DMA_SxCR_EN);

    DMA1->LIFCR = 0x003D0000U;

    // Initialize Timer Output
    TIM3->CCR2 = 0;
    TIM3->CNT = 0;
    TIM3->EGR = TIM_EGR_UG;
    TIM3->SR = 0;

    // Set DMA Buffer
    DMA1_Stream2->M0AR = (uint32_t)pwmData;
    DMA1_Stream2->NDTR = DMA_SIZE;

    // Start Transmission
    DMA1_Stream2->CR |= DMA_SxCR_EN;
    TIM3->DIER |= TIM_DIER_UDE;
    TIM3->CR1 |= TIM_CR1_CEN;

    uint32_t start = msTicks;
    bool error = false;

    // Wait for DMA Completion
    while (!(DMA1->LISR & DMA_LISR_TCIF2))
    {
        if ((DMA1->LISR &
            (DMA_LISR_TEIF2 |
             DMA_LISR_DMEIF2 |
             DMA_LISR_FEIF2)) ||
            (uint32_t)(msTicks - start) >= 30U)
        {
            error = true;
            break;
        }
    }

    // Stop DMA
    TIM3->DIER &= ~TIM_DIER_UDE;
    DMA1_Stream2->CR &= ~DMA_SxCR_EN;

    while (DMA1_Stream2->CR & DMA_SxCR_EN);

    // Force DATA LOW
    TIM3->CCR2 = 0;
    TIM3->EGR = TIM_EGR_UG;
    TIM3->CR1 &= ~TIM_CR1_CEN;

    DMA1->LIFCR = 0x003D0000U;

    delay_ms(1);

    return !error;
}

// ========================================
// Main Function
// ========================================

int main(void)
{
    RCC_PLL_init();
    SysTick_init();

    // Tera Term: 9600 baud
    USART_init(USART2, PA_2, PA_3, 9600);

    USART2->CR1 &= ~USART_CR1_RXNEIE;
    NVIC_DisableIRQ(USART2_IRQn);
    NVIC_ClearPendingIRQ(USART2_IRQn);

    printf("\r\n=== LED ONLY TEST ===\r\n");

    LED_init_test();

    // Wait for power stabilization
    delay_ms(1000);

    printf("LED Count: %u\r\n", LED_COUNT);
    printf("Brightness: %u/255\r\n", LED_BRIGHTNESS);

    // Turn all LEDs OFF first
    LED_show_blue(0);

    delay_ms(1000);

    // Automatically turn all LEDs ON
    printf("[LED] Turning ON...\r\n");

    while (1)
    {
        // Repeat the same blue LED frame
        if (LED_show_blue(LED_BRIGHTNESS))
        {
            printf("[LED] DMA OK\r\n");
        }
        else
        {
            printf("[ERROR] DMA FAILED\r\n");
        }

        delay_ms(1000);
    }
}
