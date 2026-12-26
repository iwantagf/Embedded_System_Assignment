#include "motor.h"
#include "main.h"

static const uint16_t MOTOR_PIN[2] = { MOTOR1_GPIO_PIN, MOTOR2_GPIO_PIN };
static uint32_t motor_start[2] = { 0U, 0U };
static uint32_t motor_ms[2]    = { 0U, 0U };

void Motor_Init(void) {
    __HAL_RCC_GPIOE_CLK_ENABLE();

    /* Drive PE2 and PE3 LOW before configuring as outputs so motors never glitch */
    HAL_GPIO_WritePin(MOTOR_GPIO_PORT, MOTOR1_GPIO_PIN | MOTOR2_GPIO_PIN, GPIO_PIN_RESET);

    GPIO_InitTypeDef gpio = {0};
    gpio.Pin   = MOTOR1_GPIO_PIN | MOTOR2_GPIO_PIN;
    gpio.Mode  = GPIO_MODE_OUTPUT_PP;
    gpio.Pull  = GPIO_NOPULL;
    gpio.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(MOTOR_GPIO_PORT, &gpio);

    HAL_GPIO_WritePin(MOTOR_GPIO_PORT, MOTOR1_GPIO_PIN | MOTOR2_GPIO_PIN, GPIO_PIN_RESET);
    motor_ms[0] = 0U;
    motor_ms[1] = 0U;
}

void Motor_Buzz(int index, uint32_t ms) {
    if (index < 0 || index > 1 || ms == 0U) {
        return;
    }
    motor_start[index] = HAL_GetTick();
    motor_ms[index]    = ms;
    HAL_GPIO_WritePin(MOTOR_GPIO_PORT, MOTOR_PIN[index], GPIO_PIN_SET);
}

void Motor_StopAll(void) {
    for (int i = 0; i < 2; i++) {
        motor_ms[i] = 0U;
        HAL_GPIO_WritePin(MOTOR_GPIO_PORT, MOTOR_PIN[i], GPIO_PIN_RESET);
    }
}

void Motor_Update(void) {
    uint32_t now = HAL_GetTick();
    for (int i = 0; i < 2; i++) {
        if ((motor_ms[i] != 0U) && ((now - motor_start[i]) >= motor_ms[i])) {
            HAL_GPIO_WritePin(MOTOR_GPIO_PORT, MOTOR_PIN[i], GPIO_PIN_RESET);
            motor_ms[i] = 0U;
        }
    }
}
