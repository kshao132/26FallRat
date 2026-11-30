/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.h
  * @brief          : Header for main.c file.
  *                   This file contains the common defines of the application.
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

/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef __MAIN_H
#define __MAIN_H

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "stm32f4xx_hal.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */

/* USER CODE END Includes */

/* Exported types ------------------------------------------------------------*/
/* USER CODE BEGIN ET */

/* USER CODE END ET */

/* Exported constants --------------------------------------------------------*/
/* USER CODE BEGIN EC */

/* USER CODE END EC */

/* Exported macro ------------------------------------------------------------*/
/* USER CODE BEGIN EM */

/* USER CODE END EM */

void HAL_TIM_MspPostInit(TIM_HandleTypeDef *htim);

/* Exported functions prototypes ---------------------------------------------*/
void Error_Handler(void);

/* USER CODE BEGIN EFP */

/* USER CODE END EFP */

/* Private defines -----------------------------------------------------------*/
#define LED_Pin GPIO_PIN_13
#define LED_GPIO_Port GPIOC
#define Button_Pin GPIO_PIN_0
#define Button_GPIO_Port GPIOA
#define Button_EXTI_IRQn EXTI0_IRQn
#define Emitter4_Pin GPIO_PIN_1
#define Emitter4_GPIO_Port GPIOA
#define Receiver4_Pin GPIO_PIN_2
#define Receiver4_GPIO_Port GPIOA
#define Emitter3_Pin GPIO_PIN_3
#define Emitter3_GPIO_Port GPIOA
#define Receiver3_Pin GPIO_PIN_4
#define Receiver3_GPIO_Port GPIOA
#define Receiver2_Pin GPIO_PIN_6
#define Receiver2_GPIO_Port GPIOA
#define Emitter2_Pin GPIO_PIN_7
#define Emitter2_GPIO_Port GPIOA
#define Receiver1_Pin GPIO_PIN_0
#define Receiver1_GPIO_Port GPIOB
#define Emitter1_Pin GPIO_PIN_1
#define Emitter1_GPIO_Port GPIOB
#define L_Encoder_1_Pin GPIO_PIN_8
#define L_Encoder_1_GPIO_Port GPIOA
#define L_Encoder_2_Pin GPIO_PIN_9
#define L_Encoder_2_GPIO_Port GPIOA
#define R_Encoder_1_Pin GPIO_PIN_4
#define R_Encoder_1_GPIO_Port GPIOB
#define R_Encoder_2_Pin GPIO_PIN_5
#define R_Encoder_2_GPIO_Port GPIOB
#define RightMotorBwd_Pin GPIO_PIN_6
#define RightMotorBwd_GPIO_Port GPIOB
#define RightMotorFwd_Pin GPIO_PIN_7
#define RightMotorFwd_GPIO_Port GPIOB
#define LeftMotorFwd_Pin GPIO_PIN_8
#define LeftMotorFwd_GPIO_Port GPIOB
#define LeftMotorBwd_Pin GPIO_PIN_9
#define LeftMotorBwd_GPIO_Port GPIOB

/* USER CODE BEGIN Private defines */

/* USER CODE END Private defines */

#ifdef __cplusplus
}
#endif

#endif /* __MAIN_H */
