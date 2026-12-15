/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Encoder_MDC100
  *
  * Qué hace:
  *   - TIM3 en modo encoder cuenta los pulsos de A (PB4) y B (PB5).
  *   - Cada 10 ms lee cuánto avanzó el contador; cada 100 ms calcula la
  *     velocidad y la imprime por USART2 (puerto serie del ST-LINK).
  *   - El Index (PB3) da un pulso por vuelta: cuenta vueltas y mide cuántas
  *     cuentas hubo entre dos Index (debe salir ±10000 si todo está bien).
  *   - LD2 parpadea cada 500 ms para saber que el programa corre.
  *   - DAC1 (PA4) manda la referencia de velocidad al MDC100 por JP3-2.
  *     En el monitor serie escribe un número de 0 a 100 y Enter.
  *
  * Ejemplo de salida:
  *   rpm: 2987.4 | w: 312.8 rad/s | cuentas/vuelta: 10000 | vueltas: 152 | vel: 50 % (2.40 V)
  ******************************************************************************
  */
/* USER CODE END Header */

#include "main.h"

/* USER CODE BEGIN Includes */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
/* USER CODE END Includes */

DAC_HandleTypeDef hdac1;

TIM_HandleTypeDef htim3;
UART_HandleTypeDef huart2;

/* USER CODE BEGIN PV */
static volatile uint32_t vueltas = 0;          /* pulsos de Index recibidos   */
static volatile int32_t  cuentas_por_vuelta = 0; /* cuentas entre dos Index   */
static volatile uint16_t cnt_ultimo_index = 0;
static volatile uint8_t  hubo_index = 0;

/* Comando de velocidad que llega por el puerto serie */
static uint8_t  rx_byte;
static char     rx_linea[8];
static volatile uint8_t rx_len = 0;
static volatile uint8_t rx_listo = 0;
static uint8_t  vel_pct = 0;        /* 0–100 % */
static uint32_t dac_mv  = DAC_MV_MIN;
/* USER CODE END PV */

void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_TIM3_Init(void);
static void MX_USART2_UART_Init(void);
static void MX_DAC1_Init(void);

/* USER CODE BEGIN 0 */

/* Imprime un número con un decimal a partir de su valor x10 (sin floats). */
static int fmt_x10(char *buf, size_t n, int32_t v_x10)
{
  const char *signo = (v_x10 < 0) ? "-" : "";
  if (v_x10 < 0) v_x10 = -v_x10;
  return snprintf(buf, n, "%s%ld.%ld", signo, (long)(v_x10 / 10), (long)(v_x10 % 10));
}

static void imprimir(const char *s)
{
  HAL_UART_Transmit(&huart2, (const uint8_t *)s, (uint16_t)strlen(s), 100);
}

/* 0–100 % → 1.5–3.3 V en PA4 */
static void fijar_velocidad(uint8_t pct)
{
  if (pct > 100) pct = 100;
  vel_pct = pct;
  dac_mv  = DAC_MV_MIN + ((uint32_t)(DAC_MV_MAX - DAC_MV_MIN) * pct) / 100;
  uint32_t codigo = (dac_mv * 4095U) / VDDA_MV;
  HAL_DAC_SetValue(&hdac1, DAC_CHANNEL_1, DAC_ALIGN_12B_R, codigo);
}

/* USER CODE END 0 */

int main(void)
{
  HAL_Init();
  SystemClock_Config();

  MX_GPIO_Init();
  MX_TIM3_Init();
  MX_USART2_UART_Init();
  MX_DAC1_Init();

  /* USER CODE BEGIN 2 */
  HAL_TIM_Encoder_Start(&htim3, TIM_CHANNEL_ALL);
  HAL_DAC_Start(&hdac1, DAC_CHANNEL_1);
  fijar_velocidad(0);                         /* arranca en la velocidad mínima */
  HAL_UART_Receive_IT(&huart2, &rx_byte, 1);  /* escucha el comando de velocidad */
  imprimir("\r\nEncoder_MDC100 listo. Escribe la velocidad (0-100) y Enter.\r\n");

  uint16_t cnt_anterior = (uint16_t)__HAL_TIM_GET_COUNTER(&htim3);
  int32_t  suma_100ms   = 0;     /* cuentas acumuladas en 100 ms */
  uint32_t t_muestreo   = HAL_GetTick();
  uint32_t t_impresion  = t_muestreo;
  uint32_t t_led        = t_muestreo;
  char linea[96];
  char rpm_txt[16];
  char w_txt[16];
  char linea2[48];
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
    uint32_t ahora = HAL_GetTick();

    /* 0) ¿Llegó un número nuevo por el puerto serie? */
    if (rx_listo)
    {
      int v = atoi(rx_linea);
      if (v < 0) v = 0;
      fijar_velocidad((uint8_t)(v > 100 ? 100 : v));
      rx_len = 0;
      rx_listo = 0;
    }

    /* 1) Cada 10 ms: cuánto avanzó el contador.
     *    El cast a int16_t resuelve el desborde del contador de 16 bits
     *    (a 4500 rpm avanza 7500 cuentas en 10 ms, lejos de 32767). */
    if (ahora - t_muestreo >= PERIODO_MUESTREO_MS)
    {
      t_muestreo += PERIODO_MUESTREO_MS;
      uint16_t cnt = (uint16_t)__HAL_TIM_GET_COUNTER(&htim3);
      suma_100ms += (int16_t)(cnt - cnt_anterior);
      cnt_anterior = cnt;
    }

    /* 2) Cada 100 ms: velocidad e impresión.
     *    rpm = cuentas / 10000 [vueltas] / 0.1 [s] * 60 = cuentas * 0.06
     *    rpm x10 = cuentas * 6 / 10
     *    w [rad/s] = rpm * 2*pi / 60 = rpm * 0.104720 */
    if (ahora - t_impresion >= PERIODO_IMPRESION_MS)
    {
      t_impresion += PERIODO_IMPRESION_MS;
      int32_t rpm_x10 = (suma_100ms * 6) / 10;
      int32_t w_x10   = (int32_t)(((int64_t)rpm_x10 * 10472) / 100000);
      suma_100ms = 0;

      fmt_x10(rpm_txt, sizeof rpm_txt, rpm_x10);
      fmt_x10(w_txt, sizeof w_txt, w_x10);
      snprintf(linea, sizeof linea,
               "rpm: %s | w: %s rad/s | cuentas/vuelta: %ld | vueltas: %lu",
               rpm_txt, w_txt, (long)cuentas_por_vuelta, (unsigned long)vueltas);
      imprimir(linea);
      snprintf(linea2, sizeof linea2, " | vel: %u %% (%lu.%02lu V)\r\n",
               vel_pct, (unsigned long)(dac_mv / 1000), (unsigned long)((dac_mv % 1000) / 10));
      imprimir(linea2);
    }

    /* 3) LED de vida */
    if (ahora - t_led >= 500)
    {
      t_led += 500;
      HAL_GPIO_TogglePin(LD2_GPIO_Port, LD2_Pin);
    }
  }
  /* USER CODE END 3 */
}

/**
  * Reloj: HSI 8 MHz → PLL (/2 x16) → 64 MHz. No depende de cristal externo.
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSI;
  RCC_OscInitStruct.PLL.PLLMUL = RCC_PLL_MUL16;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK | RCC_CLOCKTYPE_SYSCLK
                              | RCC_CLOCKTYPE_PCLK1 | RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV2;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;
  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * TIM3 en modo encoder TI1 y TI2 (x4), contador de 16 bits.
  * Filtro 6 en las entradas para ignorar ruido corto.
  */
static void MX_TIM3_Init(void)
{
  TIM_Encoder_InitTypeDef sConfig = {0};
  TIM_MasterConfigTypeDef sMasterConfig = {0};

  htim3.Instance = TIM3;
  htim3.Init.Prescaler = 0;
  htim3.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim3.Init.Period = 65535;
  htim3.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
  htim3.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
  sConfig.EncoderMode = TIM_ENCODERMODE_TI12;
  sConfig.IC1Polarity = TIM_ICPOLARITY_RISING;
  sConfig.IC1Selection = TIM_ICSELECTION_DIRECTTI;
  sConfig.IC1Prescaler = TIM_ICPSC_DIV1;
  sConfig.IC1Filter = 6;
  sConfig.IC2Polarity = TIM_ICPOLARITY_RISING;
  sConfig.IC2Selection = TIM_ICSELECTION_DIRECTTI;
  sConfig.IC2Prescaler = TIM_ICPSC_DIV1;
  sConfig.IC2Filter = 6;
  if (HAL_TIM_Encoder_Init(&htim3, &sConfig) != HAL_OK)
  {
    Error_Handler();
  }
  sMasterConfig.MasterOutputTrigger = TIM_TRGO_RESET;
  sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
  if (HAL_TIMEx_MasterConfigSynchronization(&htim3, &sMasterConfig) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * USART2 (PA2/PA3) → puerto COM virtual del ST-LINK, 115200 8N1.
  */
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
  huart2.Init.OneBitSampling = UART_ONE_BIT_SAMPLE_DISABLE;
  huart2.AdvancedInit.AdvFeatureInit = UART_ADVFEATURE_NO_INIT;
  if (HAL_UART_Init(&huart2) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * DAC1 canal 1 (PA4), con buffer de salida, sin disparo externo.
  */
static void MX_DAC1_Init(void)
{
  DAC_ChannelConfTypeDef sConfig = {0};

  hdac1.Instance = DAC1;
  if (HAL_DAC_Init(&hdac1) != HAL_OK)
  {
    Error_Handler();
  }
  sConfig.DAC_Trigger = DAC_TRIGGER_NONE;
  sConfig.DAC_OutputBuffer = DAC_OUTPUTBUFFER_ENABLE;
  if (HAL_DAC_ConfigChannel(&hdac1, &sConfig, DAC_CHANNEL_1) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * GPIO: LD2 (PA5) salida; Index (PB3) interrupción por flanco de subida.
  * PB4/PB5 (TIM3) se configuran en stm32f3xx_hal_msp.c.
  */
static void MX_GPIO_Init(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};

  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();

  HAL_GPIO_WritePin(LD2_GPIO_Port, LD2_Pin, GPIO_PIN_RESET);

  GPIO_InitStruct.Pin = LD2_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(LD2_GPIO_Port, &GPIO_InitStruct);

  GPIO_InitStruct.Pin = ENC_INDEX_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_IT_RISING;
  GPIO_InitStruct.Pull = GPIO_NOPULL;   /* PB3 tolera 5 V: sin pull-up interna */
  HAL_GPIO_Init(ENC_INDEX_GPIO_Port, &GPIO_InitStruct);

  HAL_NVIC_SetPriority(EXTI3_IRQn, 0, 0);
  HAL_NVIC_EnableIRQ(EXTI3_IRQn);
}

/* USER CODE BEGIN 4 */

/* Index: un pulso por vuelta. */
void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{
  if (GPIO_Pin == ENC_INDEX_Pin)
  {
    uint16_t cnt = (uint16_t)__HAL_TIM_GET_COUNTER(&htim3);
    if (hubo_index)
    {
      cuentas_por_vuelta = (int16_t)(cnt - cnt_ultimo_index);
    }
    cnt_ultimo_index = cnt;
    hubo_index = 1;
    vueltas++;
  }
}

/* Llega un carácter por el puerto serie: se guarda hasta el Enter. */
void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
  if (huart->Instance == USART2)
  {
    if (!rx_listo)
    {
      if (rx_byte == '\r' || rx_byte == '\n')
      {
        if (rx_len > 0)
        {
          rx_linea[rx_len] = '\0';
          rx_listo = 1;
        }
      }
      else if (rx_byte >= '0' && rx_byte <= '9' && rx_len < sizeof(rx_linea) - 1)
      {
        rx_linea[rx_len++] = (char)rx_byte;
      }
    }
    HAL_UART_Receive_IT(&huart2, &rx_byte, 1);
  }
}

/* Si hubo error de recepción (p. ej. overrun), se vuelve a escuchar. */
void HAL_UART_ErrorCallback(UART_HandleTypeDef *huart)
{
  if (huart->Instance == USART2)
  {
    HAL_UART_Receive_IT(&huart2, &rx_byte, 1);
  }
}

/* USER CODE END 4 */

void Error_Handler(void)
{
  __disable_irq();
  while (1)
  {
  }
}

#ifdef USE_FULL_ASSERT
void assert_failed(uint8_t *file, uint32_t line)
{
  (void)file;
  (void)line;
}
#endif
