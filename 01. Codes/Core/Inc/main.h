/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.h
  * @brief          : Header for main.c file.
  *                   This file contains the common defines of the application.
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2024 STMicroelectronics.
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
#include "stm32g0xx_hal.h"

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

/* Exported functions prototypes ---------------------------------------------*/
void Error_Handler(void);

/* USER CODE BEGIN EFP */

/* USER CODE END EFP */

/* Private defines -----------------------------------------------------------*/
#define Sim_Reset_Pin GPIO_PIN_1
#define Sim_Reset_GPIO_Port GPIOA
#define Sim_RING_Pin GPIO_PIN_4
#define Sim_RING_GPIO_Port GPIOA
#define Sim_RING_EXTI_IRQn EXTI4_15_IRQn
#define Sim_DTR_Pin GPIO_PIN_5
#define Sim_DTR_GPIO_Port GPIOA
#define ADC_Pin GPIO_PIN_6
#define ADC_GPIO_Port GPIOA
#define LED_Pin GPIO_PIN_1
#define LED_GPIO_Port GPIOB
#define EEProm_WP_Pin GPIO_PIN_2
#define EEProm_WP_GPIO_Port GPIOB
#define NEO_Enable_Pin GPIO_PIN_8
#define NEO_Enable_GPIO_Port GPIOA
#define EXT0_Pin GPIO_PIN_15
#define EXT0_GPIO_Port GPIOA
#define GPS0_Pin GPIO_PIN_0
#define GPS0_GPIO_Port GPIOD
#define TimePulse_Pin GPIO_PIN_5
#define TimePulse_GPIO_Port GPIOB
#define TimePulse_EXTI_IRQn EXTI4_15_IRQn
#define Sim_Enable_Pin GPIO_PIN_7
#define Sim_Enable_GPIO_Port GPIOB
/* USER CODE BEGIN Private defines */
#define PHONENUMBERLENGTH (13) // \r\n
#define IDLENGTH (4)
#define APNLENGTH (1)
#define BLOCKSIZE (10)
#define INFOPAGE (4095)
#define PAGE_SIZE 16     // in Bytes
#define PAGE_NUM  4096    // number of pages
#define MAXFAILATTMETS 10
#define INVALIDDATA (0)
#define RX_BUFFER_SIZE (500)
#define RX_GPSBUFFER_SIZE (400)
#define DEBUG_EN  EN	// Writing in COM
#define EN	(1LL<<0)
#define DIS (1LL<<1)

#if defined( __ICCARM__ )
  #define DMA_BUFFER \
      _Pragma("location=\".dma_buffer\"")
#else
  #define DMA_BUFFER \
      __attribute__((section(".dma_buffer")))
#endif
/* USER CODE END Private defines */

#ifdef __cplusplus
}
#endif

#endif /* __MAIN_H */
