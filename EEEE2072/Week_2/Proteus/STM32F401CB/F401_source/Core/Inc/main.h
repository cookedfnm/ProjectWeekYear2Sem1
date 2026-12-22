/*
 * main.h - STM32F401CB (Proteus) build of the group week_2_3 project.
 *
 * Only the board set-up differs from the Nucleo-L476RG project. The task code
 * (adc.c, processing.c, comparator.c, display.c and the FFT files) is the
 * group's code; the few hardware lines that the F401 does not have are
 * swapped inside "#ifdef PROTEUS_F401" blocks (defined in build_hex.bat).
 *
 * F401 pins (Proteus schematic):
 *   PA0  ADC1 IN0  radar signal for the FFT (Nucleo: PA1)
 *   PB4  EXTI4     comparator square wave from the LM393 (Nucleo: COMP1 on PC5)
 *   PB0 RS, PB1 E, PB12..PB15 D4..D7   LM016L LCD
 *   PB5 UP, PB6 DOWN, PB7 RIGHT, PB8 LEFT   buttons to GND
 *   PA2/PA3  USART2 -> virtual terminal, 115200 8N1
 *   PA5  LED
 * Timers (the L476 names are kept so the group files compile unchanged):
 *   htim6 = TIM3  5 kHz ADC trigger (ADC_FS)          Nucleo: TIM6
 *   htim7 = TIM4  comparator window, 10 kHz tick      Nucleo: TIM7
 *   htim2 = TIM2  1 MHz time stamps (Port_Now)        Nucleo: DWT cycle counter
 */
#ifndef __MAIN_H
#define __MAIN_H
#include "stm32f4xx_hal.h"

#define LED_PORT        GPIOA
#define LED_PIN         GPIO_PIN_5
#define COMP_EXTI_PORT  GPIOB
#define COMP_EXTI_PIN   GPIO_PIN_4

/* The F401 ADC has no self-calibration. adc.c calls this L476 function,
 * so main.c provides a version that does nothing. */
#define ADC_SINGLE_ENDED 0u
HAL_StatusTypeDef HAL_ADCEx_Calibration_Start(ADC_HandleTypeDef *hadc, uint32_t mode);

uint32_t Port_Now(void);          /* 1 MHz time stamp (TIM2 + overflow count) */
void Error_Handler(void);
#endif
