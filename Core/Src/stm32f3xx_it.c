/**
  ******************************************************************************
  * @file    stm32f3xx_it.c
  * @brief   Rutinas de interrupción.
  ******************************************************************************
  */

#include "main.h"
#include "stm32f3xx_it.h"

extern UART_HandleTypeDef huart2;

void NMI_Handler(void)
{
  while (1)
  {
  }
}

void HardFault_Handler(void)
{
  while (1)
  {
  }
}

void MemManage_Handler(void)
{
  while (1)
  {
  }
}

void BusFault_Handler(void)
{
  while (1)
  {
  }
}

void UsageFault_Handler(void)
{
  while (1)
  {
  }
}

void SVC_Handler(void)
{
}

void DebugMon_Handler(void)
{
}

void PendSV_Handler(void)
{
}

void SysTick_Handler(void)
{
  HAL_IncTick();
}

/* Index del encoder (PB3) */
void EXTI3_IRQHandler(void)
{
  HAL_GPIO_EXTI_IRQHandler(ENC_INDEX_Pin);
}

/* USART2 (recibe el comando de velocidad desde la PC) */
void USART2_IRQHandler(void)
{
  HAL_UART_IRQHandler(&huart2);
}
