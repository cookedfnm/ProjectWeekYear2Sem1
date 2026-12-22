#include "adc.h"
#include "main.h"
#include <stdio.h>
#include <string.h>

// Access peripheral handles defined in main.c
//The handles let your code tell the STM32 HAL functions which hardware peripheral to use, and give those functions access to its configuration and state.
extern ADC_HandleTypeDef hadc1; //ADC handle
extern TIM_HandleTypeDef htim6; //timer handle
extern UART_HandleTypeDef huart2; //UART handle

// ADC variables
uint16_t adc_buffer[ADC_N];
volatile uint8_t adc_ready = 0;

// Calibrate ADC b4 sampling
void ADC_Init(void)
{
    if (HAL_ADCEx_Calibration_Start( //the calibration reduces the ADC’s internal offset error
        &hadc1, ADC_SINGLE_ENDED) != HAL_OK) //checks whether the calibration operation succeeded
    	//HAL_OK is a status value used by the STM32 HAL library. It means an operation completed successfully
    {
        Error_Handler(); //defined in main() which creates an infinite loop
    }
}

// Start sampling
void ADC_StartSampling(void)
{
    adc_ready = 0; //reset the ready flag

    __HAL_TIM_SET_COUNTER(&htim6, 0); //reset timer back to 0

    //prepare the ADC and DMA (starts the ADC with DMA)
    if (HAL_ADC_Start_DMA(&hadc1,
                         (uint32_t *)adc_buffer,//array [1024]
                         ADC_N) != HAL_OK)
    {
        Error_Handler();
    }
    //the ADC is ready, but it waits for triggers from TIM6

    //start the timer
    if (HAL_TIM_Base_Start(&htim6) != HAL_OK) //0-199 then capture
    {
        Error_Handler();
    }
}

// Send samples through UART (Universal Asynchronous Receiver/Transmitter) Connect STM32 with another device
void ADC_SendData(void)
{
    char msg[50];

    //***************************************uncomment to display voltage***************************************
//    for (int i = 0; i < ADC_N; i++)
//    {
//        // Convert ADC reading to millivolts.
//        // This assumes the ADC reference voltage is 3.3 V.
//        uint32_t millivolts =
//            ((uint32_t)adc_buffer[i] * 3300u) / 4095u;
//
//        // Format as volts, for example: 1.650 V
//        snprintf(msg, sizeof(msg), "%lu.%03lu V\r\n",
//                 (unsigned long)(millivolts / 1000u),
//                 (unsigned long)(millivolts % 1000u));
//
//        HAL_UART_Transmit(&huart2,
//                          (uint8_t *)msg,
//                          strlen(msg),
//                          100);
//    }
    //***********************************************************************************************************

    for (int i = 0; i < ADC_N; i++)
    {
        snprintf(msg, sizeof(msg), "%u\r\n", //writes formatted text into msg; %u an unsigned integer
                 (unsigned int)adc_buffer[i]);

        HAL_UART_Transmit(&huart2, //use UART2
                          (uint8_t *)msg, //pass the message as bytes, as expected by the HAL function
                          strlen(msg), //send only the number of characters in the message, not all 50 positions
                          100); //allow up to 100 milliseconds for this transmission before it times out
    }
}

// DMA completion callback
void HAL_ADC_ConvCpltCallback(ADC_HandleTypeDef *hadc) //points to an ADC handle: a structure containing information about an ADC, including its configuration and state
{
    if (hadc->Instance == ADC1) //calls it when the ADC conversion transfer completes; ensure triggered by ADC1
    {
        HAL_TIM_Base_Stop(&htim6); //stops the timer
        adc_ready = 1;
    }
    //if the ADC that triggered this callback is ADC1, execute the code inside the braces.
}

//DMA will just overwrite the previous array adc_buffer
