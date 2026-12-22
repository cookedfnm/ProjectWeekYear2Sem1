/* PC test only: fake HAL pieces so display.c compiles on a PC */
#include "main.h"
GPIO_TypeDef *GPIOA,*GPIOB,*GPIOC; uint32_t SystemCoreClock=80000000; DWT_T*DWT; CD_T*CoreDebug;
CM_T*ADC123_COMMON; ADC_T*ADC2; RCC_T*RCC; UART_HandleTypeDef huart2;
void HAL_GPIO_Init(GPIO_TypeDef*a,GPIO_InitTypeDef*b){(void)a;(void)b;} int HAL_GPIO_ReadPin(GPIO_TypeDef*a,uint16_t b){(void)a;(void)b;return 1;}
void HAL_GPIO_WritePin(GPIO_TypeDef*a,uint16_t b,int c){(void)a;(void)b;(void)c;} void HAL_Delay(uint32_t a){(void)a;} uint32_t HAL_GetTick(void){return 0;}
int HAL_UART_Receive(UART_HandleTypeDef*a,uint8_t*b,uint16_t c,uint32_t d){(void)a;(void)b;(void)c;(void)d;return 1;}
int HAL_UART_Transmit(UART_HandleTypeDef*a,uint8_t*b,uint16_t c,uint32_t d){(void)a;(void)b;(void)c;(void)d;return 0;}
