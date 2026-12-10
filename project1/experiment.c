#include "ecSTM32F4v2.h"

#define JKIT_BUTTON_PIN PA_4
#define MOTOR_PWM_PIN PA_0
#define MOTOR_DIR_PIN PC_2
#define IR_PIN PA_1

// FND pins
PinName_t pinFND[8] = {PB_0, PB_1, PB_2, PB_3, PB_4, PB_5, PB_6, PB_7};
PinName_t selectFND[4] = {PA_10, PA_11, PC_4, PC_3};

//Mode , initialization
typedef enum {
    MODE_OFF,
    MODE_MID,
    MODE_HIGH
}   MotorState;
MotorState state = MODE_OFF;

// IR detect
volatile uint8_t present_IR = 0;

uint8_t numDisplay1 = 0;
uint8_t selectFND1 = 0;

int button_state = 1;
int prev_button_state = 1;



void setup(void);
void Button_Task(void);
void Change_State(MotorState nextstate);
void FND_Task(void);
void Motor_Control(void);


int main(){
    setup();

    while(1){
        Button_Task();
        Motor_Control();
        FND_Task();
    }
}

void setup(void){
    RCC_PLL_init();
    SysTick_init();
    // FND initialzation
    FND_init(pinFND);
    FND_select_init(selectFND);

    //JKIT BUTTON 
    GPIO_init(JKIT_BUTTON_PIN , INPUT);
    GPIO_pupd(JKIT_BUTTON_PIN ,1);

    // Motor direction: fixed LOW
    GPIO_init(MOTOR_DIR_PIN, OUTPUT);
    GPIO_otype(MOTOR_DIR_PIN, PUSH_PULL);
    GPIO_pupd(MOTOR_DIR_PIN, NO_PUPD);
    GPIO_write(MOTOR_DIR_PIN, LOW);

    //motor PWM
    PWM_init(MOTOR_PWM_PIN, 1U);
    PWM_duty(MOTOR_PWM_PIN, 0.0f);

    //IR digital output
    GPIO_init(IR_PIN, INPUT);
    GPIO_pupd(IR_PIN, PULL_UP);

    EXTI_init(IR_PIN, BOTH, 1);
    present_IR = (GPIO_read(IR_PIN) == LOW);
}

void Button_Task(void){
    button_state = GPIO_read(JKIT_BUTTON_PIN);

    if(prev_button_state == HIGH && button_state == LOW){
         if (state == MODE_OFF || !present_IR){
        switch (state){
        case MODE_OFF:
            Change_State(MODE_MID);
            break;

        case MODE_MID:
            Change_State(MODE_HIGH);
            break;    

        case MODE_HIGH:
            Change_State(MODE_OFF);
            break;    

        default:
            Change_State(MODE_OFF);
            break;
        }
    }
        delay_ms(50);
    }   prev_button_state = button_state;
}

void Change_State(MotorState nextstate){
    if(state == nextstate){
        return;
    }
    state = nextstate;
    switch (state) {
    case MODE_OFF:
        numDisplay1 = 0;
        // TODO: Set motor output to 0%.
        break;

    case MODE_MID:
        numDisplay1 = 1;
        // TODO: Set motor output to 50%.
        break;

    case MODE_HIGH:
        numDisplay1 = 2;
        // TODO: Set motor output to 100%.
        break;

    default:
        state = MODE_OFF;
        numDisplay1 = 0;
        break;
    }
}


void FND_Task(void){

    //display present FND state
    FND_select(selectFND1);
    FND_display(numDisplay1);
}

void Motor_Control(void)
{
    // Pause without changing the selected mode.
    if (present_IR) {
        PWM_duty(MOTOR_PWM_PIN, 0.0f);
        return;
    }

    switch (state) {
    case MODE_OFF:
        PWM_duty(MOTOR_PWM_PIN, 0.0f);
        break;

    case MODE_MID:
        PWM_duty(MOTOR_PWM_PIN, 0.5f);
        break;

    case MODE_HIGH:
        PWM_duty(MOTOR_PWM_PIN, 1.0f);
        break;

    default:
        PWM_duty(MOTOR_PWM_PIN, 0.0f);
        break;
    }
}


void EXTI9_5_IRQHandler(void){
    if(is_pending_EXTI(IR_PIN)){
        clear_pending_EXTI(IR_PIN);
        present_IR = (GPIO_read(IR_PIN) == LOW);
    }
}