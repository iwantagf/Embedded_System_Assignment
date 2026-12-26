#ifndef MAIN_H
#define MAIN_H

#ifdef __cplusplus
extern "C" {
#endif

#include "stm32f4xx_hal.h"
#include "stm32f429i_discovery.h"
#include "stm32f429i_discovery_lcd.h"
#include "stm32f429i_discovery_sdram.h"
#include "stm32f429i_discovery_ts.h"

/* Hardware pinout per RULES.md */
#define POT1_GPIO_PORT      GPIOC
#define POT1_GPIO_PIN       GPIO_PIN_3      /* ADC1_IN13: Player 1 (bottom) */

#define POT2_GPIO_PORT      GPIOA
#define POT2_GPIO_PIN       GPIO_PIN_5      /* ADC1_IN5:  Player 2 (top) */

#define MOTOR_GPIO_PORT     GPIOE
#define MOTOR1_GPIO_PIN     GPIO_PIN_2      /* Motor 1: Player 1 */
#define MOTOR2_GPIO_PIN     GPIO_PIN_3      /* Motor 2: Player 2 / AI */

extern ADC_HandleTypeDef hadc1;
extern DMA_HandleTypeDef hdma_adc1;

void Error_Handler(void);

#ifdef __cplusplus
}
#endif

#endif /* MAIN_H */
