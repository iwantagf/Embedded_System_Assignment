#include "stm32f4xx_it.h"
#include "main.h"
#include "motor.h"

void NMI_Handler(void) {
    Motor_StopAll();
    while (1) {
    }
}

void HardFault_Handler(void) {
    Motor_StopAll();
    while (1) {
    }
}

void MemManage_Handler(void) {
    Motor_StopAll();
    while (1) {
    }
}

void BusFault_Handler(void) {
    Motor_StopAll();
    while (1) {
    }
}

void UsageFault_Handler(void) {
    Motor_StopAll();
    while (1) {
    }
}

void SVC_Handler(void) {
}

void DebugMon_Handler(void) {
}

void PendSV_Handler(void) {
}

void SysTick_Handler(void) {
    HAL_IncTick();
}

void DMA2_Stream0_IRQHandler(void) {
    HAL_DMA_IRQHandler(&hdma_adc1);
}
