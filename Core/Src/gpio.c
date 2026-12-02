/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    gpio.c
  * @brief   This file provides code for the configuration
  *          of all used GPIO pins.
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */

/* Includes ------------------------------------------------------------------*/
#include "gpio.h"

/* USER CODE BEGIN 0 */

/* USER CODE END 0 */

/*----------------------------------------------------------------------------*/
/* Configure GPIO                                                             */
/*----------------------------------------------------------------------------*/
/* USER CODE BEGIN 1 */

static TIM_HandleTypeDef htimFan_;

static void FanPwm_Init(void)
{
  TIM_OC_InitTypeDef sFanPwmConfig = {0};
  GPIO_InitTypeDef sFanGpioConfig = {0};

  __HAL_RCC_TIM2_CLK_ENABLE();

  /* TIM2 runs at 72 MHz: 2400 x 1000 counts give a 30 Hz supply PWM. */
  htimFan_.Instance = TIM2;
  htimFan_.Init.Prescaler = 2400U - 1U;
  htimFan_.Init.CounterMode = TIM_COUNTERMODE_UP;
  htimFan_.Init.Period = 1000U - 1U;
  htimFan_.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
  htimFan_.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
  if (HAL_TIM_PWM_Init(&htimFan_) != HAL_OK)
  {
    Error_Handler();
  }

  sFanPwmConfig.OCMode = TIM_OCMODE_PWM1;
  sFanPwmConfig.Pulse = (htimFan_.Init.Period + 1U) * 100 / 100U;
  sFanPwmConfig.OCPolarity = TIM_OCPOLARITY_HIGH;
  sFanPwmConfig.OCFastMode = TIM_OCFAST_DISABLE;
  if (HAL_TIM_PWM_ConfigChannel(&htimFan_, &sFanPwmConfig, TIM_CHANNEL_2) != HAL_OK)
  {
    Error_Handler();
  }

  /* PA1 (A1_PWM) drives Q2 for both fans on P3. */
  sFanGpioConfig.Pin = GPIO_PIN_1;
  sFanGpioConfig.Mode = GPIO_MODE_AF_PP;
  sFanGpioConfig.Pull = GPIO_NOPULL;
  sFanGpioConfig.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOA, &sFanGpioConfig);

  if (HAL_TIM_PWM_Start(&htimFan_, TIM_CHANNEL_2) != HAL_OK)
  {
    Error_Handler();
  }
}

/* USER CODE END 1 */

/** Configure pins as
        * Analog
        * Input
        * Output
        * EVENT_OUT
        * EXTI
*/
void MX_GPIO_Init(void)
{

  GPIO_InitTypeDef GPIO_InitStruct = {0};

  /* GPIO Ports Clock Enable */
  __HAL_RCC_GPIOC_CLK_ENABLE();
  __HAL_RCC_GPIOD_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(boardLED_GPIO_Port, boardLED_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOB, oled_sda_Pin|oled_scl_Pin, GPIO_PIN_SET);

  /*Configure GPIO pin : boardLED_Pin */
  GPIO_InitStruct.Pin = boardLED_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(boardLED_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pins : k1_Pin k2_Pin k3_Pin k4_Pin */
  GPIO_InitStruct.Pin = k1_Pin|k2_Pin|k3_Pin|k4_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_PULLUP;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

  /*Configure GPIO pins : oled_sda_Pin oled_scl_Pin */
  GPIO_InitStruct.Pin = oled_sda_Pin|oled_scl_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
  GPIO_InitStruct.Pull = GPIO_PULLUP;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

  FanPwm_Init();
}

/* USER CODE BEGIN 2 */

/* USER CODE END 2 */
