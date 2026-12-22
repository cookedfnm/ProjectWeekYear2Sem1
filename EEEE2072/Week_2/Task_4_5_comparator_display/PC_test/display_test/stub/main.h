#pragma once
#include <stdint.h>
typedef struct{int x;}GPIO_TypeDef; typedef struct{uint32_t Pin,Mode,Pull,Speed;}GPIO_InitTypeDef;
typedef struct{int x;}UART_HandleTypeDef;
extern GPIO_TypeDef *GPIOA,*GPIOB,*GPIOC; extern uint32_t SystemCoreClock;
typedef struct{uint32_t CYCCNT,CTRL;}DWT_T; extern DWT_T*DWT; typedef struct{uint32_t DEMCR;}CD_T; extern CD_T*CoreDebug;
#define CoreDebug_DEMCR_TRCENA_Msk 1
#define DWT_CTRL_CYCCNTENA_Msk 1
#define GPIO_PIN_4 16
#define GPIO_PIN_5 32
#define GPIO_PIN_6 64
#define GPIO_PIN_7 128
#define GPIO_PIN_8 256
#define GPIO_PIN_9 512
#define GPIO_PIN_10 1024
#define GPIO_PIN_13 8192
#define GPIO_PIN_SET 1
#define GPIO_PIN_RESET 0
#define GPIO_MODE_OUTPUT_PP 1
#define GPIO_MODE_INPUT 0
#define GPIO_NOPULL 0
#define GPIO_SPEED_FREQ_LOW 0
#define HAL_OK 0
#define __HAL_RCC_GPIOA_CLK_ENABLE()
#define __HAL_RCC_GPIOB_CLK_ENABLE()
#define __HAL_RCC_GPIOC_CLK_ENABLE()
void HAL_GPIO_Init(GPIO_TypeDef*,GPIO_InitTypeDef*);int HAL_GPIO_ReadPin(GPIO_TypeDef*,uint16_t);
void HAL_GPIO_WritePin(GPIO_TypeDef*,uint16_t,int);void HAL_Delay(uint32_t);uint32_t HAL_GetTick(void);
int HAL_UART_Receive(UART_HandleTypeDef*,uint8_t*,uint16_t,uint32_t);int HAL_UART_Transmit(UART_HandleTypeDef*,uint8_t*,uint16_t,uint32_t);
typedef struct{uint32_t CCR;}CM_T; extern CM_T*ADC123_COMMON;
typedef struct{uint32_t CR,ISR,SMPR1,SQR1,DR;}ADC_T; extern ADC_T*ADC2;
typedef struct{uint32_t AHB2ENR;}RCC_T; extern RCC_T*RCC;
#define RCC_AHB2ENR_ADCEN 1
#define ADC_CCR_CKMODE 0x30000
#define ADC_CR_DEEPPWD 1
#define ADC_CR_ADVREGEN 2
#define ADC_CR_ADCALDIF 4
#define ADC_CR_ADCAL 8
#define ADC_CR_ADEN 16
#define ADC_CR_ADSTART 32
#define ADC_ISR_ADRDY 1
#define ADC_ISR_EOC 2
#define ADC_SMPR1_SMP5_Pos 15
#define ADC_SQR1_SQ1_Pos 6
#define GPIO_PIN_0 1
#define GPIO_MODE_ANALOG_ADC_CONTROL 3
