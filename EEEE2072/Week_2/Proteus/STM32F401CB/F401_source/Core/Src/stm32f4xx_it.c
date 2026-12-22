/* stm32f4xx_it.c - interrupt handlers, STM32F401CB (Proteus) build */
#include "main.h"

extern DMA_HandleTypeDef hdma_adc1;
extern ADC_HandleTypeDef hadc1;
extern TIM_HandleTypeDef htim7;
extern TIM_HandleTypeDef htim2;

void NMI_Handler(void)        { while (1) { } }
void HardFault_Handler(void)  { while (1) { } }
void MemManage_Handler(void)  { while (1) { } }
void BusFault_Handler(void)   { while (1) { } }
void UsageFault_Handler(void) { while (1) { } }
void SVC_Handler(void)        { }
void DebugMon_Handler(void)   { }
void PendSV_Handler(void)     { }
void SysTick_Handler(void)    { HAL_IncTick(); }

void DMA2_Stream0_IRQHandler(void) { HAL_DMA_IRQHandler(&hdma_adc1); }   /* ADC DMA (Nucleo: DMA1_Channel1) */
/* One ADC sample (see adc.c). The Proteus F401 model raises this interrupt
   once per conversion but HAL_ADC_IRQHandler does not see the EOC flag, so
   the conversion-complete callback is called directly. */
void ADC_IRQHandler(void)
{
  ADC1->SR &= ~(ADC_SR_EOC | ADC_SR_OVR | ADC_SR_STRT);
  HAL_ADC_ConvCpltCallback(&hadc1);
}
void EXTI4_IRQHandler(void)        { HAL_GPIO_EXTI_IRQHandler(GPIO_PIN_4); } /* comparator edge (Nucleo: COMP) */
void TIM4_IRQHandler(void)         { HAL_TIM_IRQHandler(&htim7); }       /* comparator window (Nucleo: TIM7) */
void TIM2_IRQHandler(void)         { HAL_TIM_IRQHandler(&htim2); }       /* time stamp overflow */
