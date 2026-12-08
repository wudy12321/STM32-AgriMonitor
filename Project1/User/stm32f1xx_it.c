/*
 * 中断入口模板：保留 ST 原版权声明。当前 SysTick 每毫秒更新 HAL 时间基准，供超时与采样周期使用。
 * USART1 中断实现在 SYSTEM/usart/usart.c，USART3 中断实现在 BSP/WIFI/esp8266_uart.c。
 */
/** 
  ******************************************************************************
  * @file    Templates_LL/Src/stm32F1xx_it.c
  * @author  MCD Application Team
  * @brief   Main Interrupt Service Routines.
  *          This file provides temp1late for all exceptions handler and
  *          peripherals interrupt service routine.
  ******************************************************************************
  * @attention
  *
  * <h2><center>&copy; Copyright (c) 2017 STMicroelectronics.
  * All rights reserved.</center></h2>
  *
  * This software component is licensed by ST under BSD 3-Clause license,
  * the "License"; You may not use this file except in compliance with the
  * License. You may obtain a copy of the License at:
  *                        opensource.org/licenses/BSD-3-Clause
  *
  ******************************************************************************
  */

/* Includes ------------------------------------------------------------------*/
#include "./stm32f1xx_it.h"

/** @addtogroup STM32F1xx_LL_Examples
  * @{
  */

/** @addtogroup Templates_LL
  * @{
  */

/* Private typedef -----------------------------------------------------------*/
/* Private define ------------------------------------------------------------*/
/* Private macro -------------------------------------------------------------*/
/* Private variables ---------------------------------------------------------*/

/* Private function prototypes -----------------------------------------------*/
/* Private functions ---------------------------------------------------------*/

/******************************************************************************/
/*            Cortex-M3 Processor Exceptions Handlers                         */
/******************************************************************************/

/**
  * @brief  不可屏蔽中断入口；当前函数体为空。
  * @param  None
  * @retval None
  */
void NMI_Handler(void)
{
}

/**
  * @brief  硬件故障入口；当前停在循环内，方便调试定位。
  * @param  None
  * @retval None
  */
void HardFault_Handler(void)
{
  /* 发生硬件故障后停在这里，可暂停调试器查看调用栈和寄存器 */
  while (1)
  {
  }
}

/**
  * @brief  内存管理异常入口；当前停在循环内。
  * @param  None
  * @retval None
  */
void MemManage_Handler(void)
{
  /* 发生内存管理异常后停在这里 */
  while (1)
  {
  }
}

/**
  * @brief  总线访问异常入口；当前停在循环内。
  * @param  None
  * @retval None
  */
void BusFault_Handler(void)
{
  /* 发生总线异常后停在这里 */
  while (1)
  {
  }
}

/**
  * @brief  非法指令等用法异常入口；当前停在循环内。
  * @param  None
  * @retval None
  */
void UsageFault_Handler(void)
{
  /* 发生用法异常后停在这里 */
  while (1)
  {
  }
}

/**
  * @brief  系统服务调用入口；当前裸机演示未使用。
  * @param  None
  * @retval None
  */
void SVC_Handler(void)
{
}

/**
  * @brief  调试监控异常入口；当前函数体为空。
  * @param  None
  * @retval None
  */
void DebugMon_Handler(void)
{
}

/**
  * @brief  PendSV 异常入口；当前裸机演示未使用任务切换。
  * @param  None
  * @retval None
  */
void PendSV_Handler(void)
{
}

/**
  * @brief  系统毫秒节拍入口；调用 HAL_IncTick 让 HAL_GetTick 的计数继续增加。
  * @param  None
  * @retval None
  */
void SysTick_Handler(void)
{
    //计数加1
    HAL_IncTick();
}

/******************************************************************************/
/*                 STM32F1xx Peripherals Interrupt Handlers                   */
/*  Add here the Interrupt Handler for the used peripheral(s) (PPP), for the  */
/*  available peripheral interrupt handler's name please refer to the startup */
/*  file (startup_stm32f1xx.s).                                               */
/******************************************************************************/



/**
  * @}
  */

/**
  * @}
  */

/************************ (C) COPYRIGHT STMicroelectronics *****END OF FILE****/
