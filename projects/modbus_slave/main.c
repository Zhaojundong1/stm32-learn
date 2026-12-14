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

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include <stdio.h>
#include <string.h>
#include "uart_ringbuf.h"
#include "debug.h"          // DBG / DBG_Hex
#include "modbus.h"         // CRC16 / MB_Poll
#include "mb_regs.h"        // 寄存器表
#include "uart_ringbuf.h"   // ring_buf 等
#include "soft_i2c.h"
#include "bh1750.h"
#include "ds18b20.h"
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
UART_HandleTypeDef huart1;
UART_HandleTypeDef huart2;
DMA_HandleTypeDef hdma_usart1_rx;
DMA_HandleTypeDef hdma_usart2_rx;

/* USER CODE BEGIN PV */
uint8_t  dma_rx[RX_BUF_SIZE];
uint8_t  ring_buf[RX_BUF_SIZE];
volatile uint16_t ring_head = 0;
volatile uint16_t ring_tail = 0;

static uint8_t  ds_state   = 0;                     /* 温度状态机：0=空闲，1=转换中 */
static uint32_t ds_start   = 0;                     /* 转换开始的时间戳 */
static uint32_t last_light = 0;                     /* 上次读光照的时间戳 */
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_DMA_Init(void);
static void MX_USART1_UART_Init(void);
static void MX_USART2_UART_Init(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
#if MB_DEBUG                                          // 只有调试打开时才编译这个自测函数

static void CRC_SelfTest(void)                        // 自测函数：验证 CRC 算法没被改坏
{
    char buf[80];                                     // 打印缓冲
    uint16_t c;                                       // 存计算结果

    uint8_t t1[] = {0x01,0x03,0x00,0x00,0x00,0x02};   // 测试向量 1
    uint8_t t2[] = {0x01,0x03,0x04,0x00,0xFA,0x01,0x2C};
    uint8_t t3[] = {0x01,0x06,0x00,0x01,0x00,0x64};
    uint8_t t4[] = {0x01,0x03,0x00,0x00,0x00,0x01};

    c = CRC16(t1, sizeof(t1));                        // 算第一组
    sprintf(buf, "T1 %04X %s\r\n", c, (c == 0x0BC4) ? "PASS" : "FAIL");   // 格式化结果
    DBG("%s", buf);                                   // 发出去（原来这里是 Uart_Print）

    c = CRC16(t2, sizeof(t2));                        // 第二组
    sprintf(buf, "T2 %04X %s\r\n", c, (c == 0x4FDA) ? "PASS" : "FAIL");
    DBG("%s", buf);                                   // 换成 DBG

    c = CRC16(t3, sizeof(t3));                        // 第三组
    sprintf(buf, "T3 %04X %s\r\n", c, (c == 0xE1D9) ? "PASS" : "FAIL");
    DBG("%s", buf);                                   // 换成 DBG

    c = CRC16(t4, sizeof(t4));                        // 第四组
    sprintf(buf, "T4 %04X %s\r\n", c, (c == 0x0A84) ? "PASS" : "FAIL");
    DBG("%s", buf);                                   // 换成 DBG

    uint8_t t5[] = {0x01,0x03,0x00,0x00,0x00,0x02,0xC4,0x0B};   // 整帧含 CRC
    c = CRC16(t5, sizeof(t5));                        // 再算一遍，应为 0
    sprintf(buf, "T5 %04X %s\r\n", c, (c == 0x0000) ? "PASS" : "FAIL");
    DBG("%s", buf);                                   // 换成 DBG
}

#endif                                                // MB_DEBUG 结束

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
  MX_DMA_Init();
  MX_USART1_UART_Init();
  MX_USART2_UART_Init();
  /* USER CODE BEGIN 2 */
#if MB_DEBUG                        // 只有调试模式才跑自测
CRC_SelfTest();                     // 上电跑一遍 CRC 回归测试
#endif                              // 与 BEGIN 0 里的 #if 配对

  HAL_NVIC_DisableIRQ(DMA1_Channel6_IRQn);

  __HAL_DMA_DISABLE_IT(&hdma_usart2_rx, DMA_IT_TC | DMA_IT_HT | DMA_IT_TE);

  DBG("\r\n-- modbus slave ready, addr=%02X --\r\n", MB_SLAVE_ADDR);   // 上电提示

  MB_Init();                                          // 初始化四张寄存器表（必须早于启动接收）

  HAL_UART_Receive_DMA(&huart2, dma_rx, RX_BUF_SIZE);

  __HAL_UART_ENABLE_IT(&huart2, UART_IT_IDLE);

  SoftI2C_Init();                         /* 初始化两条线 */
  BH1750_Init();                          /* 唤醒并进入连续测量模式 */

  uint16_t raw = BH1750_ReadRaw();

  if (raw != 0xFFFF)                          /* 不是错误标志才写进寄存器 */
  {
      mb_input[0] = raw;
      uint32_t lux10 = (uint32_t)raw * 100 / 12;
      DBG("raw=%u  lux=%u.%u\r\n", raw, lux10 / 10, lux10 % 10);
  }
  else
  {
      DBG("BH1750 read fail\r\n");            /* 三次都失败，打出来看频率 */
  }

  DS18B20_Init();                                     /* 配置 PA1 为开漏 */
  uint8_t ds_presence = DS18B20_Reset();              /* 复位并检测存在脉冲 */
  DBG("DS18B20 presence=%d\r\n", ds_presence);        /* 0 = 检测到设备 */

  int16_t raw_t = DS18B20_ReadRaw();          /* 读原始温度 */
  int32_t t100  = (int32_t)raw_t * 625 / 100; /* raw × 0.0625，放大 100 倍避免浮点 */

  if (t100 < 0)                               /* 负温度单独处理 */
      DBG("temp=-%d.%02d C\r\n", (-t100) / 100, (-t100) % 100);
  else
      DBG("temp=%d.%02d C\r\n", t100 / 100, t100 % 100);

  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    MB_Poll();                                          /* Modbus 从机轮询，每圈必须调 */

    /* ===== 光照：每 500ms 读一次 ===== */
    if (HAL_GetTick() - last_light >= 500)              /* 时间到了 */
    {
        last_light = HAL_GetTick();                     /* 更新时间戳 */

        uint16_t raw_light = BH1750_ReadRaw();          /* 读光照原始值 */
        if (raw_light != 0xFFFF)                        /* 不是错误标志才写 */
        {
            mb_input[0] = raw_light;                    /* 30001 = 光照原始值 */
        }
    }

    /* ===== 温度：状态机，全程不阻塞 ===== */
    if (ds_state == 0)                                  /* 空闲状态：启动一次转换 */
    {
        DS18B20_StartConvert();                         /* 发 0x44，发完立刻返回 */
        ds_start = HAL_GetTick();                       /* 记下开始时间 */
        ds_state = 1;                                   /* 切到"转换中" */
    }
    else if (ds_state == 1)                             /* 转换中：检查时间到没 */
    {
        if (HAL_GetTick() - ds_start >= 750)            /* 满 750ms，转换完成 */
        {
            int16_t raw_temp = DS18B20_ReadResult();    /* 读结果 */
            mb_input[1] = (uint16_t)((int32_t)raw_temp * 625 / 100);  /* 30002 = 温度 × 100 */

            ds_state = 0;                               /* 回到空闲，下一圈重新启动 */
        }
    }
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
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

/**
  * @brief USART1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_USART1_UART_Init(void)
{

  /* USER CODE BEGIN USART1_Init 0 */

  /* USER CODE END USART1_Init 0 */

  /* USER CODE BEGIN USART1_Init 1 */

  /* USER CODE END USART1_Init 1 */
  huart1.Instance = USART1;
  huart1.Init.BaudRate = 115200;
  huart1.Init.WordLength = UART_WORDLENGTH_8B;
  huart1.Init.StopBits = UART_STOPBITS_1;
  huart1.Init.Parity = UART_PARITY_NONE;
  huart1.Init.Mode = UART_MODE_TX_RX;
  huart1.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart1.Init.OverSampling = UART_OVERSAMPLING_16;
  if (HAL_UART_Init(&huart1) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN USART1_Init 2 */

  /* USER CODE END USART1_Init 2 */

}

/**
  * @brief USART2 Initialization Function
  * @param None
  * @retval None
  */
static void MX_USART2_UART_Init(void)
{

  /* USER CODE BEGIN USART2_Init 0 */

  /* USER CODE END USART2_Init 0 */

  /* USER CODE BEGIN USART2_Init 1 */

  /* USER CODE END USART2_Init 1 */
  huart2.Instance = USART2;
  huart2.Init.BaudRate = 115200;
  huart2.Init.WordLength = UART_WORDLENGTH_8B;
  huart2.Init.StopBits = UART_STOPBITS_1;
  huart2.Init.Parity = UART_PARITY_NONE;
  huart2.Init.Mode = UART_MODE_TX_RX;
  huart2.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart2.Init.OverSampling = UART_OVERSAMPLING_16;
  if (HAL_UART_Init(&huart2) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN USART2_Init 2 */

  /* USER CODE END USART2_Init 2 */

}

/**
  * Enable DMA controller clock
  */
static void MX_DMA_Init(void)
{

  /* DMA controller clock enable */
  __HAL_RCC_DMA1_CLK_ENABLE();

  /* DMA interrupt init */
  /* DMA1_Channel5_IRQn interrupt configuration */
  HAL_NVIC_SetPriority(DMA1_Channel5_IRQn, 0, 0);
  HAL_NVIC_EnableIRQ(DMA1_Channel5_IRQn);
  /* DMA1_Channel6_IRQn interrupt configuration */
  HAL_NVIC_SetPriority(DMA1_Channel6_IRQn, 0, 0);
  HAL_NVIC_EnableIRQ(DMA1_Channel6_IRQn);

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
  __HAL_RCC_GPIOD_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(RS485_DE_GPIO_Port, RS485_DE_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pin : RS485_DE_Pin */
  GPIO_InitStruct.Pin = RS485_DE_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(RS485_DE_GPIO_Port, &GPIO_InitStruct);

  /* USER CODE BEGIN MX_GPIO_Init_2 */

  /* USER CODE END MX_GPIO_Init_2 */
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
