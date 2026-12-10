
#include "ecSTM32F4v2.h"
#include "ecPWM2.h"
#include <stdint.h>
#include <stdio.h>

#define MOTOR_PIN       PB_6
#define PWM_PERIOD_US   50

void setup(void);

// Motor stop
void Motor_stop(void)
{
    PWM_duty(MOTOR_PIN, 0.0f);
}

// Motor vibration
void Motor_vibrate(float duty, uint32_t duration)
{
    PWM_duty(MOTOR_PIN, duty);

    delay_ms(duration);

    Motor_stop();
}

int main(void)
{
    setup();

    printf("\r\n=== VIBRATION MOTOR TEST ===\r\n");
    printf("1: PWM 50%%\r\n");
    printf("2: PWM 70%%\r\n");
    printf("3: PWM 100%%\r\n");
    printf("b: Alert vibration\r\n");
    printf("0: Motor OFF\r\n");

    while (1)
    {
        // Receive keyboard input
        if (USART2->SR & USART_SR_RXNE)
        {
            char key = (char)(USART2->DR & 0xFF);

            switch (key)
            {
                case '1':
                    printf("MOTOR: 50%%\r\n");
                    Motor_vibrate(0.5f, 500);
                    break;

                case '2':
                    printf("MOTOR: 70%%\r\n");
                    Motor_vibrate(0.7f, 500);
                    break;

                case '3':
                    printf("MOTOR: 100%%\r\n");
                    Motor_vibrate(1.0f, 500);
                    break;

                case 'b':
                case 'B':
                    printf("ALERT VIBRATION\r\n");

                    Motor_vibrate(1.0f, 200);

                    delay_ms(150);

                    Motor_vibrate(1.0f, 200);
                    break;

                case '0':
                    Motor_stop();
                    printf("MOTOR OFF\r\n");
                    break;

                default:
                    break;
            }
        }
    }
}

void setup(void)
{
    RCC_PLL_init();
    SysTick_init();
    USART2_init();

    // UART polling mode
    USART2->CR1 &= ~USART_CR1_RXNEIE;

    // PB6: TIM4_CH1
    // 50 us period = 20 kHz
    PWM_init_us(MOTOR_PIN, PWM_PERIOD_US);

    // Initial motor OFF
    PWM_duty(MOTOR_PIN, 0.0f);
}
