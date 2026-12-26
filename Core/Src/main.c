#include "main.h"
#include "input.h"
#include "motor.h"
#include "pong.h"

ADC_HandleTypeDef hadc1;
DMA_HandleTypeDef hdma_adc1;

static void SystemClock_Config(void);
static void MX_DMA_Init(void);
static void MX_ADC1_Init(void);

int main(void) {
    /* 1. Reset peripherals, initialize Flash interface and 1 ms SysTick */
    HAL_Init();

    /* 2. Immediately force PE2 & PE3 LOW so vibration motors cannot buzz on boot */
    Motor_Init();

    /* 3. Configure system clock to 180 MHz (HSE 8 MHz + PLL + Over-Drive) */
    SystemClock_Config();

    /* 4. Optional status LEDs on Discovery board (PG13 green, PG14 red) */
    BSP_LED_Init(LED3);
    BSP_LED_Init(LED4);

    /* 5. Initialize LCD (LTDC, SDRAM, SPI5, ILI9341) and Touchscreen (I2C3, STMPE811) via BSP */
    if (BSP_LCD_Init() != LCD_OK) {
        Error_Handler();
    }
    if (BSP_TS_Init(SCREEN_W, SCREEN_H) != TS_OK) {
        /* Signal touch init issue on Red LED but keep running LCD */
        BSP_LED_On(LED4);
    }

    /* 6. Initialize DMA before ADC1 (strictly required per RULES.md) */
    MX_DMA_Init();
    MX_ADC1_Init();

    /* 7. Start continuous ADC1 DMA sampling & initialize Pong double-buffered screen */
    Input_Init();
    Pong_Init();

    /* Green LED ON = system initialized cleanly */
    BSP_LED_On(LED3);

    /* 8. Main 50 Hz (20 ms) game loop with continuous non-blocking motor update */
    uint32_t last = HAL_GetTick();
    while (1) {
        Motor_Update();

        uint32_t now = HAL_GetTick();
        if ((now - last) >= GAME_TICK_MS) {
            if ((now - last) > 100U) {
                last = now;
            } else {
                last += GAME_TICK_MS;
            }

            Input_Update();
            Game_Update();
            Game_Draw();
        }
    }
}

static void SystemClock_Config(void) {
    RCC_OscInitTypeDef osc = {0};
    RCC_ClkInitTypeDef clk = {0};

    __HAL_RCC_PWR_CLK_ENABLE();
    __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE1);

    /* HSE = 8 MHz -> PLL: 8 / 8 * 360 / 2 = 180 MHz */
    osc.OscillatorType = RCC_OSCILLATORTYPE_HSE;
    osc.HSEState       = RCC_HSE_ON;
    osc.PLL.PLLState   = RCC_PLL_ON;
    osc.PLL.PLLSource  = RCC_PLLSOURCE_HSE;
    osc.PLL.PLLM       = 8U;
    osc.PLL.PLLN       = 360U;
    osc.PLL.PLLP       = RCC_PLLP_DIV2;
    osc.PLL.PLLQ       = 7U;
    if (HAL_RCC_OscConfig(&osc) != HAL_OK) {
        Error_Handler();
    }

    /* Enable Over-Drive mode for 180 MHz operation on STM32F429 */
    if (HAL_PWREx_EnableOverDrive() != HAL_OK) {
        Error_Handler();
    }

    /* HCLK = 180 MHz, PCLK1 = 45 MHz (/4), PCLK2 = 90 MHz (/2), Flash 5 WS */
    clk.ClockType      = RCC_CLOCKTYPE_HCLK | RCC_CLOCKTYPE_SYSCLK
                       | RCC_CLOCKTYPE_PCLK1 | RCC_CLOCKTYPE_PCLK2;
    clk.SYSCLKSource   = RCC_SYSCLKSOURCE_PLLCLK;
    clk.AHBCLKDivider  = RCC_SYSCLK_DIV1;
    clk.APB1CLKDivider = RCC_HCLK_DIV4;
    clk.APB2CLKDivider = RCC_HCLK_DIV2;
    if (HAL_RCC_ClockConfig(&clk, FLASH_LATENCY_5) != HAL_OK) {
        Error_Handler();
    }
}

static void MX_DMA_Init(void) {
    __HAL_RCC_DMA2_CLK_ENABLE();

    HAL_NVIC_SetPriority(DMA2_Stream0_IRQn, 5U, 0U);
    HAL_NVIC_EnableIRQ(DMA2_Stream0_IRQn);
}

static void MX_ADC1_Init(void) {
    ADC_ChannelConfTypeDef ch = {0};

    /* ADC1: 12-bit, scan mode, continuous, DMA circular continuous requests */
    hadc1.Instance                   = ADC1;
    hadc1.Init.ClockPrescaler        = ADC_CLOCK_SYNC_PCLK_DIV4; /* 90/4 = 22.5 MHz */
    hadc1.Init.Resolution            = ADC_RESOLUTION_12B;
    hadc1.Init.ScanConvMode          = ENABLE;
    hadc1.Init.ContinuousConvMode    = ENABLE;
    hadc1.Init.DiscontinuousConvMode = DISABLE;
    hadc1.Init.ExternalTrigConvEdge  = ADC_EXTERNALTRIGCONVEDGE_NONE;
    hadc1.Init.ExternalTrigConv      = ADC_SOFTWARE_START;
    hadc1.Init.DataAlign             = ADC_DATAALIGN_RIGHT;
    hadc1.Init.NbrOfConversion       = 2U;
    hadc1.Init.DMAContinuousRequests = ENABLE;
    hadc1.Init.EOCSelection          = ADC_EOC_SEQ_CONV;
    if (HAL_ADC_Init(&hadc1) != HAL_OK) {
        Error_Handler();
    }

    /* Rank 1: PC3 -> ADC1_IN13 (Player 1 potentiometer), >= 84 cycles */
    ch.Channel      = ADC_CHANNEL_13;
    ch.Rank         = 1U;
    ch.SamplingTime = ADC_SAMPLETIME_144CYCLES;
    if (HAL_ADC_ConfigChannel(&hadc1, &ch) != HAL_OK) {
        Error_Handler();
    }

    /* Rank 2: PA5 -> ADC1_IN5 (Player 2 potentiometer), >= 84 cycles */
    ch.Channel      = ADC_CHANNEL_5;
    ch.Rank         = 2U;
    ch.SamplingTime = ADC_SAMPLETIME_144CYCLES;
    if (HAL_ADC_ConfigChannel(&hadc1, &ch) != HAL_OK) {
        Error_Handler();
    }
}

void Error_Handler(void) {
    Motor_StopAll();
    BSP_LED_On(LED4);
    __disable_irq();
    while (1) {
    }
}
