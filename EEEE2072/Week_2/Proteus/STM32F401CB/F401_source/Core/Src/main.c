/*
 * main.c - STM32F401CB (Proteus) build of the group week_2_3 project.
 *          Tasks 2 (ADC + FFT), 4 (comparator), 5 (LCD menu) and 7 (all together).
 *
 * Start-up and the main loop are copied from the group's Nucleo main.c.
 * Only the peripheral set-up below is F401 specific (see main.h).
 * Clock: HSI 16 MHz straight to SYSCLK (no crystal in the schematic).
 */
#include "main.h"
#include <stdio.h>
#include <string.h>
#include "adc.h"
#include "processing.h"
#include "display.h"
#include "comparator.h"
#define RADAR_FREQ 10.525e9f
ADC_HandleTypeDef  hadc1;
DMA_HandleTypeDef  hdma_adc1;
TIM_HandleTypeDef  htim6;    /* = TIM3, ADC trigger  */
TIM_HandleTypeDef  htim7;    /* = TIM4, comparator window */
TIM_HandleTypeDef  htim2;    /* = TIM2, 1 MHz time stamps */
UART_HandleTypeDef huart2;

static void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_DMA_Init(void);
static void MX_ADC1_Init(void);
static void MX_USART2_UART_Init(void);
static void MX_TIM6_Init(void);
static void MX_TIM7_Init(void);
static void MX_TIM2_Init(void);

int main(void)
{
  HAL_Init();
  SystemClock_Config();

  MX_GPIO_Init();
  MX_DMA_Init();
  MX_ADC1_Init();
  MX_USART2_UART_Init();
  MX_TIM6_Init();
  MX_TIM7_Init();
  MX_TIM2_Init();
  if (HAL_TIM_Base_Start_IT(&htim2) != HAL_OK) Error_Handler();   /* time stamps */

  /* same order as the Nucleo main.c */
  Display_Init();
  ADC_Init();
  Processing_Init();
  Comparator_Init();
  ADC_StartSampling();

  /* LED stays off: display.c switches it on only when the speed is over the limit alarm */

  /* ---- main loop: copied from the group's Nucleo main.c ---- */
  while (1)
  {
      Display_Poll();

      if (adc_ready == 1u)
      {
          HAL_ADC_Stop_DMA(&hadc1);
          if (Display_IsReady() && Display_GetSource() == DISPLAY_SOURCE_ADC)
          {
              float frequency = Processing_GetFrequency(adc_buffer);
              float speed = Processing_GetSpeed(frequency, RADAR_FREQ);
              char msg[64];
              Display_ShowSpeed(speed, frequency);
              Display_FormatLog(msg, sizeof msg, frequency, speed);
              HAL_UART_Transmit(&huart2, (uint8_t *)msg, (uint16_t)strlen(msg), 100);
          }
          ADC_StartSampling();
      }

      float comparator_frequency, comparator_speed;
      if (Comparator_ReadResult(&comparator_frequency, &comparator_speed))
      {
          if (Display_IsReady() && Display_GetSource() == DISPLAY_SOURCE_COMPARATOR)
          {
              float frequency = comparator_frequency;
              float speed = comparator_speed;
              char msg[64];
              Display_ShowSpeed(speed, frequency);
              Display_FormatLog(msg, sizeof msg, frequency, speed);
              HAL_UART_Transmit(&huart2, (uint8_t *)msg, (uint16_t)strlen(msg), 100);
          }
      }
  }
}

/* HSI 16 MHz straight to SYSCLK, no PLL */
static void SystemClock_Config(void)
{
  RCC_OscInitTypeDef osc = {0};
  RCC_ClkInitTypeDef clk = {0};
  __HAL_RCC_PWR_CLK_ENABLE();
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE2);
  osc.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  osc.HSIState = RCC_HSI_ON;
  osc.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  osc.PLL.PLLState = RCC_PLL_NONE;
  if (HAL_RCC_OscConfig(&osc) != HAL_OK) Error_Handler();
  clk.ClockType = RCC_CLOCKTYPE_HCLK | RCC_CLOCKTYPE_SYSCLK | RCC_CLOCKTYPE_PCLK1 | RCC_CLOCKTYPE_PCLK2;
  clk.SYSCLKSource = RCC_SYSCLKSOURCE_HSI;
  clk.AHBCLKDivider = RCC_SYSCLK_DIV1;
  clk.APB1CLKDivider = RCC_HCLK_DIV1;
  clk.APB2CLKDivider = RCC_HCLK_DIV1;
  if (HAL_RCC_ClockConfig(&clk, FLASH_LATENCY_0) != HAL_OK) Error_Handler();
}

static void MX_GPIO_Init(void)
{
  GPIO_InitTypeDef g = {0};
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();
  __HAL_RCC_GPIOC_CLK_ENABLE();
  HAL_GPIO_WritePin(LED_PORT, LED_PIN, GPIO_PIN_RESET);
  g.Pin = LED_PIN; g.Mode = GPIO_MODE_OUTPUT_PP; g.Pull = GPIO_NOPULL; g.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(LED_PORT, &g);
  /* comparator square wave: PB4 rising edge. EXTI4 is switched on in
     Comparator_Init, after the LCD start-up (edges from power-on stop the
     Proteus SysTick, so HAL_Delay in Display_Init would never return). */
  g.Pin = COMP_EXTI_PIN; g.Mode = GPIO_MODE_IT_RISING; g.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(COMP_EXTI_PORT, &g);
  HAL_NVIC_SetPriority(EXTI4_IRQn, 0, 0);
}

static void MX_DMA_Init(void)
{
  __HAL_RCC_DMA2_CLK_ENABLE();
  HAL_NVIC_SetPriority(DMA2_Stream0_IRQn, 1, 0);
  HAL_NVIC_EnableIRQ(DMA2_Stream0_IRQn);
}

/* ADC1 IN0 (PA0), one conversion per TIM3 trigger, DMA normal mode (as the Nucleo) */
static void MX_ADC1_Init(void)
{
  ADC_ChannelConfTypeDef ch = {0};
  hadc1.Instance = ADC1;
  hadc1.Init.ClockPrescaler = ADC_CLOCK_SYNC_PCLK_DIV4;
  hadc1.Init.Resolution = ADC_RESOLUTION_12B;
  hadc1.Init.ScanConvMode = DISABLE;
  hadc1.Init.ContinuousConvMode = DISABLE;
  hadc1.Init.DiscontinuousConvMode = DISABLE;
  hadc1.Init.ExternalTrigConvEdge = ADC_EXTERNALTRIGCONVEDGE_RISING;
  hadc1.Init.ExternalTrigConv = ADC_EXTERNALTRIGCONV_T3_TRGO;
  hadc1.Init.DataAlign = ADC_DATAALIGN_RIGHT;
  hadc1.Init.NbrOfConversion = 1;
  hadc1.Init.DMAContinuousRequests = DISABLE;
  hadc1.Init.EOCSelection = ADC_EOC_SINGLE_CONV;
  if (HAL_ADC_Init(&hadc1) != HAL_OK) Error_Handler();
  ch.Channel = ADC_CHANNEL_0;
  ch.Rank = 1;
  ch.SamplingTime = ADC_SAMPLETIME_84CYCLES;
  if (HAL_ADC_ConfigChannel(&hadc1, &ch) != HAL_OK) Error_Handler();
}

/* htim6 = TIM3: 16 MHz / 3200 = 5 kHz = ADC_FS, update -> TRGO -> ADC */
static void MX_TIM6_Init(void)
{
  TIM_MasterConfigTypeDef m = {0};
  htim6.Instance = TIM3;
  htim6.Init.Prescaler = 0;
  htim6.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim6.Init.Period = (16000000u / ADC_FS) - 1u;
  htim6.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
  htim6.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
  if (HAL_TIM_Base_Init(&htim6) != HAL_OK) Error_Handler();
  m.MasterOutputTrigger = TIM_TRGO_UPDATE;
  m.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
  if (HAL_TIMEx_MasterConfigSynchronization(&htim6, &m) != HAL_OK) Error_Handler();
}

/* htim7 = TIM4: 16 MHz / 1600 = 10 kHz, so COMPARATOR_WINDOW_MS*10 ticks per window (as TIM7 on the Nucleo) */
static void MX_TIM7_Init(void)
{
  htim7.Instance = TIM4;
  htim7.Init.Prescaler = 1599;
  htim7.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim7.Init.Period = COMPARATOR_WINDOW_MS * 10u - 1u;
  htim7.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
  htim7.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
  if (HAL_TIM_Base_Init(&htim7) != HAL_OK) Error_Handler();
}

/* TIM2: 1 MHz, 16-bit reload (Proteus models TIM2 as 16 bit), overflows counted */
static void MX_TIM2_Init(void)
{
  htim2.Instance = TIM2;
  htim2.Init.Prescaler = 15;
  htim2.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim2.Init.Period = 0xFFFFu;
  htim2.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
  htim2.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
  if (HAL_TIM_Base_Init(&htim2) != HAL_OK) Error_Handler();
}

static void MX_USART2_UART_Init(void)
{
  huart2.Instance = USART2;
  huart2.Init.BaudRate = 115200;
  huart2.Init.WordLength = UART_WORDLENGTH_8B;
  huart2.Init.StopBits = UART_STOPBITS_1;
  huart2.Init.Parity = UART_PARITY_NONE;
  huart2.Init.Mode = UART_MODE_TX_RX;
  huart2.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart2.Init.OverSampling = UART_OVERSAMPLING_16;
  if (HAL_UART_Init(&huart2) != HAL_OK) Error_Handler();
}

/* ---- F401 versions of things the L476 has built in ---- */

/* the F401 ADC has no self-calibration: nothing to do */
HAL_StatusTypeDef HAL_ADCEx_Calibration_Start(ADC_HandleTypeDef *hadc, uint32_t mode)
{
  (void)hadc; (void)mode;
  return HAL_OK;
}

/* 32-bit 1 MHz time stamp from the 16-bit TIM2 and its overflow count */
static volatile uint32_t s_ovf;
uint32_t Port_Now(void)
{
  uint32_t primask = __get_PRIMASK();
  __disable_irq();
  uint32_t o = s_ovf;
  uint32_t c = TIM2->CNT & 0xFFFFu;
  if ((TIM2->SR & TIM_SR_UIF) && c < 0x8000u) o++;   /* overflow not counted yet */
  __set_PRIMASK(primask);
  return (o << 16) | c;
}

/* comparator edge (Nucleo: HAL_COMP_TriggerCallback in comparator.c) */
void HAL_GPIO_EXTI_Callback(uint16_t pin)
{
  if (pin == COMP_EXTI_PIN) Comparator_OnEdge();
}

/* comparator window (Nucleo: TIM7 callback in comparator.c) and TIM2 overflow */
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
  if (htim->Instance == TIM2) s_ovf++;
  else if (htim->Instance == TIM4) Comparator_OnWindowElapsed();
}

void Error_Handler(void)
{
  __disable_irq();
  while (1) { }
}
