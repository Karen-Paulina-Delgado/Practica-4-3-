/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.h
  * @brief          : Encoder_MDC100 — mide la velocidad del motor BLWR231D
  *                   con su encoder (A, B, Index) y la imprime por el puerto
  *                   serie del ST-LINK (115200 baudios).
  ******************************************************************************
  */
/* USER CODE END Header */

#ifndef __MAIN_H
#define __MAIN_H

#ifdef __cplusplus
extern "C" {
#endif

#include "stm32f3xx_hal.h"

/* USER CODE BEGIN Includes */
#include <stdint.h>
/* USER CODE END Includes */

/* USER CODE BEGIN EC */
/* Encoder: 2500 pulsos por vuelta en cada canal.
 * El timer cuenta los 4 flancos (A sube, B sube, A baja, B baja) → x4. */
#define ENC_CPR             2500
#define ENC_CUENTAS_VUELTA  (4 * ENC_CPR)   /* 10 000 cuentas por vuelta */

#define PERIODO_MUESTREO_MS 10              /* se lee el contador cada 10 ms */
#define PERIODO_IMPRESION_MS 100            /* se imprime cada 100 ms */

/* Referencia de velocidad al MDC100 (JP3-2). El driver acepta 1.5–4 V;
 * el DAC llega a 3.3 V, así que 0–100 % se reparte en 1.5–3.3 V. */
#define DAC_MV_MIN          1500
#define DAC_MV_MAX          3300
#define VDDA_MV             3300
/* USER CODE END EC */

void Error_Handler(void);

/* Private defines -----------------------------------------------------------*/
#define LD2_Pin GPIO_PIN_5
#define LD2_GPIO_Port GPIOA
#define ENC_INDEX_Pin GPIO_PIN_3
#define ENC_INDEX_GPIO_Port GPIOB
#define ENC_INDEX_EXTI_IRQn EXTI3_IRQn
#define ENC_A_Pin GPIO_PIN_4
#define ENC_A_GPIO_Port GPIOB
#define ENC_B_Pin GPIO_PIN_5
#define ENC_B_GPIO_Port GPIOB

#ifdef __cplusplus
}
#endif

#endif /* __MAIN_H */
