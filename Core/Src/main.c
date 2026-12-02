/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component

directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "usb_device.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "encoders.h"
#include <stdio.h>
#include "usbd_cdc_if.h"
#include "motors.h"
#include "irs.h"
#include "delay.h"
#include "pid.h"
#include "controller.h"
#include "guide4_config.h"
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
ADC_HandleTypeDef hadc1;
DMA_HandleTypeDef hdma_adc1;

TIM_HandleTypeDef htim1;
TIM_HandleTypeDef htim3;
TIM_HandleTypeDef htim4;

/* USER CODE BEGIN PV */

int16_t left_counts = 0;
int16_t right_counts = 0;
__attribute__((section(".noinit"))) uint32_t dfu_boot_flag;
#define DFU_MAGIC_KEY 0x12345678
volatile int button_held = 0;
volatile uint32_t press_time = 0; 

uint16_t ir1 = 0;
uint16_t ir2 = 0;
uint16_t ir3 = 0;
uint16_t ir4 = 0;

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_DMA_Init(void);
static void MX_TIM1_Init(void);
static void MX_TIM3_Init(void);
static void MX_TIM4_Init(void);
static void MX_ADC1_Init(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

/* Positive values mean forward cells or right quarter-turns.
 * A negative pivot value means a left quarter-turn. */
typedef enum { DRIVE_CELLS, PIVOT } RouteAction;
typedef struct {
    RouteAction action;
    int8_t amount;
} RouteStep;

#if GUIDE4_TEST_MODE == GUIDE4_TEST_SHORT_ROUTE
static const RouteStep selectedRoute[] = {
    {DRIVE_CELLS, 1}, {PIVOT, 1}, {DRIVE_CELLS, 1}
};
#elif GUIDE4_TEST_MODE == GUIDE4_TEST_MAZE_ROUTE
static const RouteStep selectedRoute[] = {
    {DRIVE_CELLS, 1}, {PIVOT, -1},
    {DRIVE_CELLS, 1}, {PIVOT,  1},
    {DRIVE_CELLS, 1}, {PIVOT, -1},
    {DRIVE_CELLS, 1}, {PIVOT, -1},
    {DRIVE_CELLS, 1}, {PIVOT, -1},
    {DRIVE_CELLS, 2}, {PIVOT,  1},
    {DRIVE_CELLS, 2}
};
#endif

static const RouteStep *activeRoute = NULL;
static size_t routeLength = 0;
static size_t nextStep = 0;
static uint8_t observingPause = 0;
static uint32_t pauseStartedAt = 0;
static const uint32_t routePauseMs = 50U;

/* Arm only on a short KEY press. The first step starts immediately. */
#if GUIDE4_TEST_MODE == GUIDE4_TEST_SHORT_ROUTE || GUIDE4_TEST_MODE == GUIDE4_TEST_MAZE_ROUTE
static void StartRoute(const RouteStep *steps, size_t length)
{
    if (activeRoute || currentState != STATE_IDLE || pidFault) return;
    activeRoute = steps;
    routeLength = length;
    nextStep = 0;
    observingPause = 0;
}
#endif

/* Call after PIDdone(). Wait for each step to settle, then pause without
 * blocking button handling, Teleplot, or the interrupt that drives the motors. */
static void UpdateRoute(void)
{
    if (!activeRoute) return;
    if (pidFault) {
        activeRoute = NULL;
        return;
    }
    if (currentState != STATE_IDLE) return;
    if (nextStep >= routeLength) {
        activeRoute = NULL;
        return;
    }

    if (nextStep > 0) {
        uint32_t now = HAL_GetTick();
        if (!observingPause) {
            pauseStartedAt = now;
            observingPause = 1;
        }
        if ((uint32_t)(now - pauseStartedAt) < routePauseMs) return;
    }

    RouteStep step = activeRoute[nextStep];
    if (step.action == DRIVE_CELLS) {
        move(step.amount);
    } else {
        turn(step.amount);
    }
    if (currentState != STATE_MOVING) {
        activeRoute = NULL; /* The controller rejected this command. */
        return;
    }
    ++nextStep;
    observingPause = 0;
}

/* Blink once per route step in each repeating group after a fault.
 * The KEY interrupt controls the same LED during a button press. */
static void UpdateFaultLED(void)
{
    static uint8_t wasFaulted = 0;
    static uint32_t blinkStartedAt = 0;
    uint8_t faulted = pidFault != PID_FAULT_NONE;
    if (faulted && !wasFaulted) blinkStartedAt = HAL_GetTick();
    if (faulted && HAL_GPIO_ReadPin(Button_GPIO_Port, Button_Pin) == GPIO_PIN_SET) {
        uint32_t blinkCount = nextStep ? (uint32_t)nextStep : 1U;
        uint32_t pulseTime = blinkCount * 400U;
        uint32_t phase = (HAL_GetTick() - blinkStartedAt) % (pulseTime + 1200U);
        uint8_t ledOn = phase < pulseTime && phase % 400U < 180U;
        HAL_GPIO_WritePin(LED_GPIO_Port, LED_Pin, ledOn ? GPIO_PIN_RESET : GPIO_PIN_SET);
    } else if (!faulted && wasFaulted &&
               HAL_GPIO_ReadPin(Button_GPIO_Port, Button_Pin) == GPIO_PIN_SET) {
        HAL_GPIO_WritePin(LED_GPIO_Port, LED_Pin, GPIO_PIN_SET);
    }
    wasFaulted = faulted;
}

/* Events: 0 = none, 1 = short release while stopped, 2 = hold for DFU.
 * Debounce in main; GPIO interrupt still handles the existing button LED.
 * Pressing while running stops the test; its release must not restart it. */
static uint8_t PollTestButton(void)
{
    static GPIO_PinState lastRaw = GPIO_PIN_SET;
    static GPIO_PinState stable = GPIO_PIN_SET;
    static uint32_t changedAt = 0;
    static uint32_t pressedAt = 0;
    static uint8_t longReported = 0;
    static uint8_t stoppedThisPress = 0;
    uint32_t now = HAL_GetTick();
    GPIO_PinState raw = HAL_GPIO_ReadPin(Button_GPIO_Port, Button_Pin);

    if (raw != lastRaw) {
        lastRaw = raw;
        changedAt = now;
    }
    if (raw != stable && (uint32_t)(now - changedAt) >= 30U) {
        stable = raw;
        if (stable == GPIO_PIN_RESET) {
            pressedAt = now;
            longReported = 0;
            stoppedThisPress = pidEnabled || activeRoute != NULL;
            if (stoppedThisPress) {
                activeRoute = NULL;
                stopPID();
            }
        } else if (!longReported) {
            if ((uint32_t)(now - pressedAt) >= 1000U) {
                longReported = 1;
                return 2;
            }
            if (!stoppedThisPress) return 1;
        }
    }
    if (stable == GPIO_PIN_RESET && !longReported &&
        (uint32_t)(now - pressedAt) >= 1000U) {
        longReported = 1;
        return 2;
    }
    return 0;
}

/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{

  /* USER CODE BEGIN 1 */
  
	if (dfu_boot_flag == DFU_MAGIC_KEY) {
    dfu_boot_flag = 0;
    void (*SysMemBootJump)(void) = (void (*)(void))(*((uint32_t *)0x1FFF0004));
    __set_MSP(*((uint32_t *)0x1FFF0000));
    SysMemBootJump();
    while (1);
}


  /* USER CODE END 1 */

  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_DMA_Init();
  MX_USB_DEVICE_Init();
  MX_TIM1_Init();
  MX_TIM3_Init();
  MX_TIM4_Init();
  MX_ADC1_Init();
  /* USER CODE BEGIN 2 */
HAL_TIM_Encoder_Start(&htim1, TIM_CHANNEL_ALL);
HAL_TIM_Encoder_Start(&htim3, TIM_CHANNEL_ALL);
resetEncoders();
HAL_TIM_PWM_Start(&htim4, TIM_CHANNEL_1);
HAL_TIM_PWM_Start(&htim4, TIM_CHANNEL_2);
HAL_TIM_PWM_Start(&htim4, TIM_CHANNEL_3);
HAL_TIM_PWM_Start(&htim4, TIM_CHANNEL_4);
resetMotors();
Delay_Init();
resetPID(); /* Stay stopped after flashing, power-up, or NRST. */
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
  left_counts = getLeftEncoderCounts();
  right_counts = getRightEncoderCounts();
  static unsigned int keyStarts = 0;
  uint8_t buttonEvent = PollTestButton();
  if (buttonEvent == 1) {
      ++keyStarts;
      /* Only a new manual start can acknowledge a timeout. */
      if (pidFault == PID_FAULT_TIMEOUT) {
          pidFault = PID_FAULT_NONE;
      }
#if GUIDE4_TEST_MODE == GUIDE4_TEST_ONE_CELL
      move(1);
#elif GUIDE4_TEST_MODE == GUIDE4_TEST_LEFT_TURN
      turn(-1);
#elif GUIDE4_TEST_MODE == GUIDE4_TEST_SHORT_ROUTE || GUIDE4_TEST_MODE == GUIDE4_TEST_MAZE_ROUTE
      StartRoute(selectedRoute, sizeof selectedRoute / sizeof selectedRoute[0]);
#else
#error "Unknown GUIDE4_TEST_MODE"
#endif
  }
  if (buttonEvent == 2) {
    // Blink three times before entering DFU.
    activeRoute = NULL;
    stopPID();
    for (int i = 0; i < 6; i++) {
        HAL_GPIO_TogglePin(LED_GPIO_Port, LED_Pin);
        HAL_Delay(100);
    }

    dfu_boot_flag = DFU_MAGIC_KEY;
    HAL_NVIC_SystemReset();
    }
  PIDdone();
  UpdateRoute();
  UpdateFaultLED();
  // static uint32_t last_tx = 0;
  // char buf[512];
  // if (HAL_GetTick() - last_tx >= 50) {
  //   last_tx = HAL_GetTick();
  //   int n = snprintf(buf, sizeof(buf), ">left:%d\n>right:%d\n",
  //                    left_counts, right_counts);
  //   CDC_Transmit_FS((uint8_t *) buf, (uint16_t) n);
  // }

  ir1 = readIR(IR_1);
  ir2 = readIR(IR_2);
  ir3 = readIR(IR_3);
  ir4 = readIR(IR_4);
  static uint32_t last_tx = 0;
  char buf[512];
  if (HAL_GetTick() - last_tx >= 50) {
      last_tx = HAL_GetTick();
      int n = snprintf(buf, sizeof(buf),
          ">left:%d\n"
          ">right:%d\n"
                      ">ir1:%u\n"
                      ">ir2:%u\n"
                      ">ir3:%u\n"
                      ">ir4:%u\n"
                      ">keyStarts:%u\n"
                      ">routeStep:%u\n"
                      ">distanceError:%d\n"
                      ">turnError:%d\n"
                      ">turnFault:%u\n",
                      left_counts, right_counts, ir1, ir2, ir3, ir4,
                      keyStarts, (unsigned int)nextStep,
                      (int)pidDistanceError, (int)pidAngleError,
                      (unsigned int)pidFault);
      CDC_Transmit_FS((uint8_t *) buf, (uint16_t) n);
  }

  }

  

  /* USER CODE END 3 */
}

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  /** Configure the main internal regulator output voltage
  */
  __HAL_RCC_PWR_CLK_ENABLE();
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE1);

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_ON;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLM = 25;
  RCC_OscInitStruct.PLL.PLLN = 192;
  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV2;
  RCC_OscInitStruct.PLL.PLLQ = 4;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV2;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_3) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief ADC1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_ADC1_Init(void)
{

  /* USER CODE BEGIN ADC1_Init 0 */

  /* USER CODE END ADC1_Init 0 */

  ADC_ChannelConfTypeDef sConfig = {0};

  /* USER CODE BEGIN ADC1_Init 1 */

  /* USER CODE END ADC1_Init 1 */

  /** Configure the global features of the ADC (Clock, Resolution, Data Alignment and number of conversion)
  */
  hadc1.Instance = ADC1;
  hadc1.Init.ClockPrescaler = ADC_CLOCK_SYNC_PCLK_DIV4;
  hadc1.Init.Resolution = ADC_RESOLUTION_12B;
  hadc1.Init.ScanConvMode = DISABLE;
  hadc1.Init.ContinuousConvMode = ENABLE;
  hadc1.Init.DiscontinuousConvMode = DISABLE;
  hadc1.Init.ExternalTrigConvEdge = ADC_EXTERNALTRIGCONVEDGE_NONE;
  hadc1.Init.ExternalTrigConv = ADC_SOFTWARE_START;
  hadc1.Init.DataAlign = ADC_DATAALIGN_RIGHT;
  hadc1.Init.NbrOfConversion = 1;
  hadc1.Init.DMAContinuousRequests = ENABLE;
  hadc1.Init.EOCSelection = ADC_EOC_SINGLE_CONV;
  if (HAL_ADC_Init(&hadc1) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure for the selected ADC regular channel its corresponding rank in the sequencer and its sample time.
  */
  sConfig.Channel = ADC_CHANNEL_8;
  sConfig.Rank = 1;
  sConfig.SamplingTime = ADC_SAMPLETIME_3CYCLES;
  if (HAL_ADC_ConfigChannel(&hadc1, &sConfig) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN ADC1_Init 2 */

  /* USER CODE END ADC1_Init 2 */

}

/**
  * @brief TIM1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_TIM1_Init(void)
{

  /* USER CODE BEGIN TIM1_Init 0 */

  /* USER CODE END TIM1_Init 0 */

  TIM_Encoder_InitTypeDef sConfig = {0};
  TIM_MasterConfigTypeDef sMasterConfig = {0};

  /* USER CODE BEGIN TIM1_Init 1 */

  /* USER CODE END TIM1_Init 1 */
  htim1.Instance = TIM1;
  htim1.Init.Prescaler = 0;
  htim1.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim1.Init.Period = 65535;
  htim1.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
  htim1.Init.RepetitionCounter = 0;
  htim1.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
  sConfig.EncoderMode = TIM_ENCODERMODE_TI12;
  sConfig.IC1Polarity = TIM_ICPOLARITY_RISING;
  sConfig.IC1Selection = TIM_ICSELECTION_DIRECTTI;
  sConfig.IC1Prescaler = TIM_ICPSC_DIV1;
  sConfig.IC1Filter = 0;
  sConfig.IC2Polarity = TIM_ICPOLARITY_RISING;
  sConfig.IC2Selection = TIM_ICSELECTION_DIRECTTI;
  sConfig.IC2Prescaler = TIM_ICPSC_DIV1;
  sConfig.IC2Filter = 0;
  if (HAL_TIM_Encoder_Init(&htim1, &sConfig) != HAL_OK)
  {
    Error_Handler();
  }
  sMasterConfig.MasterOutputTrigger = TIM_TRGO_RESET;
  sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
  if (HAL_TIMEx_MasterConfigSynchronization(&htim1, &sMasterConfig) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN TIM1_Init 2 */

  /* USER CODE END TIM1_Init 2 */

}

/**
  * @brief TIM3 Initialization Function
  * @param None
  * @retval None
  */
static void MX_TIM3_Init(void)
{

  /* USER CODE BEGIN TIM3_Init 0 */

  /* USER CODE END TIM3_Init 0 */

  TIM_Encoder_InitTypeDef sConfig = {0};
  TIM_MasterConfigTypeDef sMasterConfig = {0};

  /* USER CODE BEGIN TIM3_Init 1 */

  /* USER CODE END TIM3_Init 1 */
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
  sConfig.IC1Filter = 0;
  sConfig.IC2Polarity = TIM_ICPOLARITY_RISING;
  sConfig.IC2Selection = TIM_ICSELECTION_DIRECTTI;
  sConfig.IC2Prescaler = TIM_ICPSC_DIV1;
  sConfig.IC2Filter = 0;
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
  /* USER CODE BEGIN TIM3_Init 2 */

  /* USER CODE END TIM3_Init 2 */

}

/**
  * @brief TIM4 Initialization Function
  * @param None
  * @retval None
  */
static void MX_TIM4_Init(void)
{

  /* USER CODE BEGIN TIM4_Init 0 */

  /* USER CODE END TIM4_Init 0 */

  TIM_MasterConfigTypeDef sMasterConfig = {0};
  TIM_OC_InitTypeDef sConfigOC = {0};

  /* USER CODE BEGIN TIM4_Init 1 */

  /* USER CODE END TIM4_Init 1 */
  htim4.Instance = TIM4;
  htim4.Init.Prescaler = 0;
  htim4.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim4.Init.Period = 19199;
  htim4.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
  htim4.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
  if (HAL_TIM_PWM_Init(&htim4) != HAL_OK)
  {
    Error_Handler();
  }
  sMasterConfig.MasterOutputTrigger = TIM_TRGO_RESET;
  sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
  if (HAL_TIMEx_MasterConfigSynchronization(&htim4, &sMasterConfig) != HAL_OK)
  {
    Error_Handler();
  }
  sConfigOC.OCMode = TIM_OCMODE_PWM1;
  sConfigOC.Pulse = 0;
  sConfigOC.OCPolarity = TIM_OCPOLARITY_HIGH;
  sConfigOC.OCFastMode = TIM_OCFAST_DISABLE;
  if (HAL_TIM_PWM_ConfigChannel(&htim4, &sConfigOC, TIM_CHANNEL_1) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_TIM_PWM_ConfigChannel(&htim4, &sConfigOC, TIM_CHANNEL_2) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_TIM_PWM_ConfigChannel(&htim4, &sConfigOC, TIM_CHANNEL_3) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_TIM_PWM_ConfigChannel(&htim4, &sConfigOC, TIM_CHANNEL_4) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN TIM4_Init 2 */

  /* USER CODE END TIM4_Init 2 */
  HAL_TIM_MspPostInit(&htim4);

}

/**
  * Enable DMA controller clock
  */
static void MX_DMA_Init(void)
{

  /* DMA controller clock enable */
  __HAL_RCC_DMA2_CLK_ENABLE();

  /* DMA interrupt init */
  /* DMA2_Stream0_IRQn interrupt configuration */
  HAL_NVIC_SetPriority(DMA2_Stream0_IRQn, 0, 0);
  HAL_NVIC_EnableIRQ(DMA2_Stream0_IRQn);

}

/**
  * @brief GPIO Initialization Function
  * @param None
  * @retval None
  */
static void MX_GPIO_Init(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};
  /* USER CODE BEGIN MX_GPIO_Init_1 */

  /* USER CODE END MX_GPIO_Init_1 */

  /* GPIO Ports Clock Enable */
  __HAL_RCC_GPIOC_CLK_ENABLE();
  __HAL_RCC_GPIOH_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(LED_GPIO_Port, LED_Pin, GPIO_PIN_SET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOA, Emitter4_Pin|Emitter3_Pin|Emitter2_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(Emitter1_GPIO_Port, Emitter1_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pin : LED_Pin */
  GPIO_InitStruct.Pin = LED_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(LED_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pin : Button_Pin */
  GPIO_InitStruct.Pin = Button_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_IT_RISING_FALLING;
  GPIO_InitStruct.Pull = GPIO_PULLUP;
  HAL_GPIO_Init(Button_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pins : Emitter4_Pin Emitter3_Pin Emitter2_Pin */
  GPIO_InitStruct.Pin = Emitter4_Pin|Emitter3_Pin|Emitter2_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  /*Configure GPIO pin : Emitter1_Pin */
  GPIO_InitStruct.Pin = Emitter1_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(Emitter1_GPIO_Port, &GPIO_InitStruct);

  /* EXTI interrupt init*/
  HAL_NVIC_SetPriority(EXTI0_IRQn, 0, 0);
  HAL_NVIC_EnableIRQ(EXTI0_IRQn);

  /* USER CODE BEGIN MX_GPIO_Init_2 */

  /* USER CODE END MX_GPIO_Init_2 */
}

/* USER CODE BEGIN 4 */
void HAL_GPIO_EXTI_Callback(uint16_t GPIO_PIN)
{
    if (GPIO_PIN == Button_Pin) {
        GPIO_PinState state =
            HAL_GPIO_ReadPin(Button_GPIO_Port, Button_Pin);

        if (state == GPIO_PIN_RESET) {
            // Button pressed: LED on, start timing.
            HAL_GPIO_WritePin(LED_GPIO_Port, LED_Pin, GPIO_PIN_RESET);

            if (!button_held) {
                press_time = HAL_GetTick();
                button_held = 1;
            }
        } else {
            // Button released: LED off, cancel timing.
            HAL_GPIO_WritePin(LED_GPIO_Port, LED_Pin, GPIO_PIN_SET);
            button_held = 0;
        }
    }
}
/* USER CODE END 4 */

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  /* User can add his own implementation to report the HAL error return state */
  __disable_irq();
  while (1)
  {
  }
  /* USER CODE END Error_Handler_Debug */
}
#ifdef USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
