cmake_minimum_required(VERSION 3.22)

project(stm32f429i_pong LANGUAGES C ASM)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# =============================================================================
# Target & Output Artifacts
# =============================================================================
set(TARGET_NAME ${PROJECT_NAME})
set(ELF_FILE    ${TARGET_NAME}.elf)
set(BIN_FILE    ${TARGET_NAME}.bin)
set(HEX_FILE    ${TARGET_NAME}.hex)
set(MAP_FILE    ${TARGET_NAME}.map)
set(LST_FILE    ${TARGET_NAME}.lst)

set(LINKER_SCRIPT "${CMAKE_CURRENT_SOURCE_DIR}/linker/stm32f429zitx.ld")

# STM32F429ZIT6 (Cortex-M4F, hard-float FPv4-SP-D16)
set(MCU_FLAGS
    -mcpu=cortex-m4
    -mthumb
    -mfpu=fpv4-sp-d16
    -mfloat-abi=hard
)

set(COMMON_DEFINES
    USE_HAL_DRIVER
    STM32F429xx
    HSE_VALUE=8000000U
    # Board MB1075E (STM32F429I-DISC1) uses Rev D/E touchscreen polarity.
    # Comment out or set TS_INVERT_Y=1 in Core/Inc/input.h if Y is inverted.
    USE_STM32F429I_DISCOVERY_REVD
)

set(COMMON_INCLUDES
    ${CMAKE_CURRENT_SOURCE_DIR}/Core/Inc
    ${CMAKE_CURRENT_SOURCE_DIR}/Drivers/CMSIS/Include
    ${CMAKE_CURRENT_SOURCE_DIR}/Drivers/CMSIS/Device/ST/STM32F4xx/Include
    ${CMAKE_CURRENT_SOURCE_DIR}/Drivers/STM32F4xx_HAL_Driver/Inc
    ${CMAKE_CURRENT_SOURCE_DIR}/Drivers/STM32F4xx_HAL_Driver/Inc/Legacy
    ${CMAKE_CURRENT_SOURCE_DIR}/Drivers/BSP/STM32F429I-Discovery
    ${CMAKE_CURRENT_SOURCE_DIR}/Drivers/BSP/Components/Common
    ${CMAKE_CURRENT_SOURCE_DIR}/Drivers/BSP/Components/ili9341
    ${CMAKE_CURRENT_SOURCE_DIR}/Drivers/BSP/Components/stmpe811
    ${CMAKE_CURRENT_SOURCE_DIR}/Utilities/Fonts
)

# =============================================================================
# STM32CubeF4 HAL + STM32F429I-Discovery BSP Library
# (Note: font*.c are #included directly by stm32f429i_discovery_lcd.c)
# =============================================================================
set(HAL_DIR ${CMAKE_CURRENT_SOURCE_DIR}/Drivers/STM32F4xx_HAL_Driver/Src)
set(BSP_DIR ${CMAKE_CURRENT_SOURCE_DIR}/Drivers/BSP/STM32F429I-Discovery)
set(CMP_DIR ${CMAKE_CURRENT_SOURCE_DIR}/Drivers/BSP/Components)

add_library(stm32f4_hal_bsp STATIC
    ${CMAKE_CURRENT_SOURCE_DIR}/Drivers/CMSIS/Device/ST/STM32F4xx/Source/Templates/system_stm32f4xx.c

    # Required HAL drivers (LTDC, DMA2D, SDRAM/FMC, SPI, I2C, ADC, DMA, GPIO, RCC, PWR, FLASH, CORTEX)
    ${HAL_DIR}/stm32f4xx_hal.c
    ${HAL_DIR}/stm32f4xx_hal_cortex.c
    ${HAL_DIR}/stm32f4xx_hal_rcc.c
    ${HAL_DIR}/stm32f4xx_hal_rcc_ex.c
    ${HAL_DIR}/stm32f4xx_hal_pwr.c
    ${HAL_DIR}/stm32f4xx_hal_pwr_ex.c
    ${HAL_DIR}/stm32f4xx_hal_flash.c
    ${HAL_DIR}/stm32f4xx_hal_flash_ex.c
    ${HAL_DIR}/stm32f4xx_hal_gpio.c
    ${HAL_DIR}/stm32f4xx_hal_dma.c
    ${HAL_DIR}/stm32f4xx_hal_dma_ex.c
    ${HAL_DIR}/stm32f4xx_hal_adc.c
    ${HAL_DIR}/stm32f4xx_hal_adc_ex.c
    ${HAL_DIR}/stm32f4xx_hal_i2c.c
    ${HAL_DIR}/stm32f4xx_hal_i2c_ex.c
    ${HAL_DIR}/stm32f4xx_hal_spi.c
    ${HAL_DIR}/stm32f4xx_hal_ltdc.c
    ${HAL_DIR}/stm32f4xx_hal_ltdc_ex.c
    ${HAL_DIR}/stm32f4xx_hal_dma2d.c
    ${HAL_DIR}/stm32f4xx_hal_sdram.c
    ${HAL_DIR}/stm32f4xx_ll_fmc.c

    # STM32F429I-Discovery BSP & Components (ILI9341 LCD + STMPE811 Touch + SDRAM)
    ${BSP_DIR}/stm32f429i_discovery.c
    ${BSP_DIR}/stm32f429i_discovery_lcd.c
    ${BSP_DIR}/stm32f429i_discovery_sdram.c
    ${BSP_DIR}/stm32f429i_discovery_ts.c
    ${BSP_DIR}/stm32f429i_discovery_io.c
    ${CMP_DIR}/ili9341/ili9341.c
    ${CMP_DIR}/stmpe811/stmpe811.c
)

target_include_directories(stm32f4_hal_bsp PUBLIC ${COMMON_INCLUDES})
target_compile_definitions(stm32f4_hal_bsp PUBLIC ${COMMON_DEFINES})
target_compile_options(stm32f4_hal_bsp PRIVATE
    ${MCU_FLAGS}
    -ffunction-sections
    -fdata-sections
    -fno-common
    -Wno-unused-parameter
    $<$<CONFIG:Debug>:-Og -g3>
    $<$<CONFIG:Release>:-O2 -g0>
)

# =============================================================================
# Pong Application Executable
# =============================================================================
add_executable(${ELF_FILE}
    ${CMAKE_CURRENT_SOURCE_DIR}/Drivers/CMSIS/Device/ST/STM32F4xx/Source/Templates/gcc/startup_stm32f429xx.s
    Core/Src/main.c
    Core/Src/stm32f4xx_it.c
    Core/Src/stm32f4xx_hal_msp.c
    Core/Src/syscalls.c
    Core/Src/motor.c
    Core/Src/input.c
    Core/Src/pong.c
)

target_compile_options(${ELF_FILE} PRIVATE
    ${MCU_FLAGS}
    -ffunction-sections
    -fdata-sections
    -fno-common
    $<$<COMPILE_LANGUAGE:C>:-Wall>
    $<$<COMPILE_LANGUAGE:C>:-Wextra>
    $<$<COMPILE_LANGUAGE:C>:-Wshadow>
    $<$<COMPILE_LANGUAGE:C>:-fno-strict-aliasing>
    $<$<CONFIG:Debug>:-Og -g3>
    $<$<CONFIG:Release>:-O2 -g0>
)

target_link_options(${ELF_FILE} PRIVATE
    ${MCU_FLAGS}
    -T${LINKER_SCRIPT}
    -specs=nano.specs
    -Wl,-Map=${CMAKE_CURRENT_BINARY_DIR}/${MAP_FILE},--cref
    -Wl,--gc-sections
    -Wl,--print-memory-usage
    -Wl,--no-warn-rwx-segments
)

target_link_libraries(${ELF_FILE} PRIVATE
    stm32f4_hal_bsp
    c
    m
    gcc
)

set_target_properties(${ELF_FILE} PROPERTIES
    LINK_DEPENDS ${LINKER_SCRIPT}
)

# =============================================================================
# Post-Build: Generate raw .bin (for st-flash), .hex, .lst and print size
# =============================================================================
add_custom_command(TARGET ${ELF_FILE} POST_BUILD
    COMMAND ${CMAKE_OBJCOPY} -O binary $<TARGET_FILE:${ELF_FILE}> ${CMAKE_CURRENT_BINARY_DIR}/${BIN_FILE}
    COMMAND ${CMAKE_OBJCOPY} -O ihex   $<TARGET_FILE:${ELF_FILE}> ${CMAKE_CURRENT_BINARY_DIR}/${HEX_FILE}
    COMMAND ${CMAKE_OBJDUMP} -h -S     $<TARGET_FILE:${ELF_FILE}> > ${CMAKE_CURRENT_BINARY_DIR}/${LST_FILE}
    COMMAND ${CMAKE_SIZE} --format=berkeley $<TARGET_FILE:${ELF_FILE}>
    COMMENT "Generating ${BIN_FILE} (for st-flash), ${HEX_FILE}, ${LST_FILE}"
)

# =============================================================================
# Flash Targets (st-flash primary, OpenOCD optional)
# =============================================================================
find_program(STFLASH_EXE st-flash)
if(STFLASH_EXE)
    add_custom_target(flash
        COMMAND ${STFLASH_EXE} --reset write ${CMAKE_CURRENT_BINARY_DIR}/${BIN_FILE} 0x08000000
        DEPENDS ${ELF_FILE}
        COMMENT "Flashing ${BIN_FILE} to 0x08000000 via st-flash"
        USES_TERMINAL
    )
    add_custom_target(erase
        COMMAND ${STFLASH_EXE} erase
        COMMENT "Erasing STM32F429 flash via st-flash"
        USES_TERMINAL
    )
endif()

find_program(OPENOCD_EXE openocd)
if(OPENOCD_EXE)
    add_custom_target(flash-openocd
        COMMAND ${OPENOCD_EXE}
            -f board/stm32f429disc1.cfg
            -c "program $<TARGET_FILE:${ELF_FILE}> verify reset exit"
        DEPENDS ${ELF_FILE}
        COMMENT "Flashing ${ELF_FILE} via OpenOCD"
        USES_TERMINAL
    )
endif()
