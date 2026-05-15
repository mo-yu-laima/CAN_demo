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
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "can.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include <string.h>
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

/* USER CODE BEGIN PV */

/*
 * CAN 通信相关变量
 */
CAN_TxHeaderTypeDef   TxHeader;     /* CAN 发送消息头 */
CAN_RxHeaderTypeDef   RxHeader;     /* CAN 接收消息头 */
uint8_t               TxData[8];    /* CAN 发送数据缓冲区 */
uint8_t               RxData[8];    /* CAN 接收数据缓冲区 */
uint32_t              TxMailbox;    /* CAN 发送邮箱号 */
uint32_t              TickCounter;  /* 时间计数（毫秒） */
uint8_t               TxCount = 0;  /* 发送计数 */

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{

  /* USER CODE BEGIN 1 */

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
  MX_CAN_Init();
  /* USER CODE BEGIN 2 */

  /*
   * CAN 过滤器配置：过滤所有 ID，掩码模式
   * 过滤器组 0，32 位，掩码位全为 0（接收所有 ID）
   */
  CAN_FilterTypeDef  CAN_Filter = {0};  // 定义CAN过滤器结构体变量并初始化为0
  CAN_Filter.FilterBank = 0;            // 使用过滤器组0
  CAN_Filter.FilterMode = CAN_FILTERMODE_IDMASK;  // 使用掩码模式
  CAN_Filter.FilterScale = CAN_FILTERSCALE_32BIT; // 32位过滤器（这个是根据ID位数来决定的，标准ID11位，扩展ID29位，直接上32位可以一劳永逸）
  CAN_Filter.FilterIdHigh = (0x100 << 5);     // 过滤器ID高16位（标准ID在高11位,所以要在16位基础上左移5位，才能与标准ID对齐）
  CAN_Filter.FilterIdLow = 0x0000;      // 过滤器ID低16位（标准ID在高11位，低16位不使用）
  CAN_Filter.FilterMaskIdHigh = (0x700 << 5); // 掩码ID高16位（标准ID在高11位,所以要在16位基础上左移5位，才能与标准ID对齐）,1 mask位表示对应位必须匹配，0 mask位表示对应位不关心，所以这里设置为0x700（111 000 000 000）表示只关心ID的高3位（即ID范围0x000-0x7FF），低8位不关心
  CAN_Filter.FilterMaskIdLow = 0x0000;  // 掩码ID低16位（0表示不匹配该位）
  CAN_Filter.FilterFIFOAssignment = CAN_RX_FIFO0; // 将接收到的报文放入FIFO0
  CAN_Filter.FilterActivation = ENABLE;  // 启用过滤器
  if (HAL_CAN_ConfigFilter(&hcan, &CAN_Filter) != HAL_OK)
  {
    /* 过滤器配置失败，进入错误处理 */
    Error_Handler();
  }

  /* 启动 CAN 通信 */
  if (HAL_CAN_Start(&hcan) != HAL_OK)
  {
    /* CAN 启动失败，进入错误处理 */
    Error_Handler();
  }

  /* LED 初始化为灭（PC13 低电平点亮） */
  HAL_GPIO_WritePin(GPIOC, GPIO_PIN_13, GPIO_PIN_SET);

  /* 初始化发送计数值 */
  TxCount = 0;

  /* 清空发送数据缓冲区 */
  memset(TxData, 0, sizeof(TxData));

  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */

    /*
     * ========== CAN 发送部分 ==========
     * 每隔 500ms 发送一帧 CAN 报文
     */
    if (HAL_GetTick() - TickCounter >= 500)
    {
      TickCounter = HAL_GetTick();

      /* 填充发送消息头：标准帧、数据帧、ID=0x123、DLC=8 */
      TxHeader.StdId = 0x123; //标识符号（标准帧）：信号ID
      TxHeader.ExtId = 0; //标识符号（扩展帧）：不使用
      TxHeader.RTR = CAN_RTR_DATA;  //远程帧标志：发送数据模式
      TxHeader.IDE = CAN_ID_STD;  //扩展帧标志：使用标准帧
      TxHeader.DLC = 8; //数据长度：8字节
      TxHeader.TransmitGlobalTime = DISABLE;  //全局时间戳：不使用 | 这个功能一般适用于对事件时间敏感的应用

      /* 填充发送数据：第1字节为递增计数，其余为固定测试数据 */
      TxData[0] = TxCount++;    /* 递增计数 */
      TxData[1] = 0x11;
      TxData[2] = 0x22;
      TxData[3] = 0x33;
      TxData[4] = 0x44;
      TxData[5] = 0x55;
      TxData[6] = 0x66;
      TxData[7] = 0x77;

      /* 将消息添加到发送邮箱 */
      if (HAL_CAN_AddTxMessage(&hcan, &TxHeader, TxData, &TxMailbox) == HAL_OK)
      {
        /* 发送成功，翻转 LED 指示 */
        HAL_GPIO_TogglePin(GPIOC, GPIO_PIN_13);
      }
    }

    /*
     * ========== CAN 接收部分 ==========
     * 轮询 FIFO0，检查是否有接收到的新报文
     */
    if (HAL_CAN_GetRxFifoFillLevel(&hcan, CAN_RX_FIFO0) > 0)
    {
      /* 从 FIFO0 读取接收到的报文 */
      if (HAL_CAN_GetRxMessage(&hcan, CAN_RX_FIFO0, &RxHeader, RxData) == HAL_OK)
      {
        /*
         * ===== CAN 接收处理逻辑 =====
         * 根据接收到的 ID 执行不同操作
         */
        switch (RxHeader.StdId)
        {
        case 0x123:
            /* ID=0x123：将接收数据原样回复，并翻转 LED */
        {
            CAN_TxHeaderTypeDef replyHeader;
            replyHeader.StdId = 0x321;
            replyHeader.ExtId = 0;
            replyHeader.RTR = CAN_RTR_DATA;
            replyHeader.IDE = CAN_ID_STD;
            replyHeader.DLC = RxHeader.DLC;
            replyHeader.TransmitGlobalTime = DISABLE;

            uint32_t replyMailbox;
            if (HAL_CAN_AddTxMessage(&hcan, &replyHeader, RxData, &replyMailbox) == HAL_OK)
            {
                HAL_GPIO_TogglePin(GPIOC, GPIO_PIN_13);
            }
            break;
        }

        case 0x456:
            if (RxData[0] == 0x01)
            {
                HAL_GPIO_WritePin(GPIOC, GPIO_PIN_13, GPIO_PIN_RESET);
            }
            else if (RxData[0] == 0x00)
            {
                HAL_GPIO_WritePin(GPIOC, GPIO_PIN_13, GPIO_PIN_SET);
            }
            break;

        default:
            break;
        }
      }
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

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_ON;
  RCC_OscInitStruct.HSEPredivValue = RCC_HSE_PREDIV_DIV1;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLMUL = RCC_PLL_MUL9;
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

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2) != HAL_OK)
  {
    Error_Handler();
  }
}

/* USER CODE BEGIN 4 */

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