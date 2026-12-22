#include "adc.h"
#include "main.h"
#include <stdio.h>
#include <string.h>

// Access peripheral handles defined in main.c
extern ADC_HandleTypeDef hadc1;
extern TIM_HandleTypeDef htim6;
extern UART_HandleTypeDef huart2;

// ADC variables
uint16_t adc_buffer[ADC_N];
volatile uint8_t adc_ready = 0;

// Calibrate ADC
void ADC_Init(void)
{
    if (HAL_ADCEx_Calibration_Start(
        &hadc1, ADC_SINGLE_ENDED) != HAL_OK)
    {
        Error_Handler();
    }
}

// Start sampling
void ADC_StartSampling(void)
{
    adc_ready = 0;

    __HAL_TIM_SET_COUNTER(&htim6, 0);

    if (HAL_ADC_Start_DMA(&hadc1,
                         (uint32_t *)adc_buffer,
                         ADC_N) != HAL_OK)
    {
        Error_Handler();
    }

    if (HAL_TIM_Base_Start(&htim6) != HAL_OK)
    {
        Error_Handler();
    }
}

// Send samples through UART
void ADC_SendData(void)
{
    char msg[50];

    for (int i = 0; i < ADC_N; i++)
    {
        snprintf(msg, sizeof(msg), "%u\r\n",
                 (unsigned int)adc_buffer[i]);

        HAL_UART_Transmit(&huart2,
                          (uint8_t *)msg,
                          strlen(msg),
                          100);
    }
}

// DMA completion callback
void HAL_ADC_ConvCpltCallback(ADC_HandleTypeDef *hadc)
{
    if (hadc->Instance == ADC1)
    {
        HAL_TIM_Base_Stop(&htim6);
        adc_ready = 1;
    }
}
