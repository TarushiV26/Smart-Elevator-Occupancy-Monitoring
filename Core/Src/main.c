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
#include <stdint.h>
#include <stdio.h>
#include <limits.h>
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
I2C_HandleTypeDef hi2c1;

/* USER CODE BEGIN PV */
#define OLED_ADDR (0x3C << 1)

void OLED_Init(void);
void OLED_Clear(void);
void OLED_Test(void);
void OLED_Command(uint8_t cmd);
void OLED_Data(uint8_t data);

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_I2C1_Init(void);
/* USER CODE BEGIN PFP */
void OLED_ShowTextTest(void);
void OLED_SetPosition(uint8_t page, uint8_t column);
void OLED_WriteString(const char *str);
int32_t HX711_ReadRaw(void);

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

#define HX711_COUNTS_PER_GRAM 56.1f
#define HX711_EMPTY_OFFSET   106050

float GetWeightGrams(int32_t raw)
{
    if (raw == INT32_MIN)
        return -1.0f;

    float weight =
        ((float)raw - HX711_EMPTY_OFFSET)
        / HX711_COUNTS_PER_GRAM;

    if (weight < 0.0f)
        weight = 0.0f;

    return weight;
}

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
  MX_I2C1_Init();
  /* USER CODE BEGIN 2 */

  OLED_Init();
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  //OLED_ShowTextTest();
  OLED_Clear();

  OLED_SetPosition(0, 0);
  OLED_WriteString("SMART ELEVATOR");

  OLED_SetPosition(2, 0);
  OLED_WriteString("COUNT:");

  OLED_SetPosition(4, 0);
  OLED_WriteString("STATUS:");

  OLED_SetPosition(6, 0);
  OLED_WriteString("WEIGHT:");


	  while (1)
	  {
		  static int occupancy = 0;
		      static int sequence = 0;
		      static uint32_t sequenceTime = 0;

		      GPIO_PinState ir1 =
		          HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_0);

		      GPIO_PinState ir2 =
		          HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_1);

		      /* Reset incomplete entry/exit sequence */
		      if (sequence != 0 && sequence != 3 &&
		          (HAL_GetTick() - sequenceTime > 2000))
		      {
		          sequence = 0;
		      }

		      /* IR direction detection */
		      if (sequence == 0)
		      {
		          if (ir1 == GPIO_PIN_RESET)
		          {
		              sequence = 1;
		              sequenceTime = HAL_GetTick();
		          }
		          else if (ir2 == GPIO_PIN_RESET)
		          {
		              sequence = 2;
		              sequenceTime = HAL_GetTick();
		          }
		      }
		      else if (sequence == 1 &&
		               ir2 == GPIO_PIN_RESET)
		      {
		          if (occupancy < 4)
		              occupancy++;

		          sequence = 3;
		      }
		      else if (sequence == 2 &&
		               ir1 == GPIO_PIN_RESET)
		      {
		          if (occupancy > 0)
		              occupancy--;

		          sequence = 3;
		      }

		      /* Rearm after both sensors are clear */
		      if (sequence == 3 &&
		          ir1 == GPIO_PIN_SET &&
		          ir2 == GPIO_PIN_SET)
		      {
		          sequence = 0;
		      }

		      /* Read load cell */
		      int32_t raw = HX711_ReadRaw();
		      float weight = GetWeightGrams(raw);

		      int overload =
		          (raw != INT32_MIN &&
		           weight > 200.0f);

		      int liftFull = (occupancy >= 4);

		      /* Status priority: OVERLOAD first */
		      OLED_SetPosition(4, 45);

		      if (raw == INT32_MIN)
		      {
		          OLED_WriteString("SENSOR ERROR ");
		      }
		      else if (overload)
		      {
		          OLED_WriteString("OVERLOAD     ");
		      }
		      else if (liftFull)
		      {
		          OLED_WriteString("LIFT FULL    ");
		      }
		      else if (occupancy == 3)
		      {
		          OLED_WriteString("NEAR FULL    ");
		      }
		      else
		      {
		          OLED_WriteString("NORMAL       ");
		      }

		      /* Green: normal capacity */
		      HAL_GPIO_WritePin(
		          GPIOA, GPIO_PIN_8,
		          (!liftFull && !overload && raw != INT32_MIN)
		              ? GPIO_PIN_SET : GPIO_PIN_RESET);

		      /* Yellow: near capacity */
		      HAL_GPIO_WritePin(
		          GPIOB, GPIO_PIN_12,
		          (occupancy == 3 && !overload &&
		           raw != INT32_MIN)
		              ? GPIO_PIN_SET : GPIO_PIN_RESET);

		      /* Red and buzzer: full OR overloaded */
		      HAL_GPIO_WritePin(
		          GPIOB, GPIO_PIN_13,
		          (liftFull || overload)
		              ? GPIO_PIN_SET : GPIO_PIN_RESET);

		      HAL_GPIO_WritePin(
		          GPIOB, GPIO_PIN_14,
		          (liftFull || overload)
		              ? GPIO_PIN_SET : GPIO_PIN_RESET);

		      /* Update count */
		      char line[22];

		      OLED_SetPosition(2, 45);
		      snprintf(line, sizeof(line), "%d    ", occupancy);
		      OLED_WriteString(line);

		      /* Update weight */
		      OLED_SetPosition(6, 45);

		      if (raw == INT32_MIN)
		      {
		          OLED_WriteString("ERROR        ");
		      }
		      else
		      {
		          snprintf(line, sizeof(line), "%ld G       ",
		                   (long)(weight + 0.5f));
		          OLED_WriteString(line);
		      }

		      HAL_Delay(100);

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
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_NONE;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_HSI;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_0) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief I2C1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_I2C1_Init(void)
{

  /* USER CODE BEGIN I2C1_Init 0 */

  /* USER CODE END I2C1_Init 0 */

  /* USER CODE BEGIN I2C1_Init 1 */

  /* USER CODE END I2C1_Init 1 */
  hi2c1.Instance = I2C1;
  hi2c1.Init.ClockSpeed = 100000;
  hi2c1.Init.DutyCycle = I2C_DUTYCYCLE_2;
  hi2c1.Init.OwnAddress1 = 0;
  hi2c1.Init.AddressingMode = I2C_ADDRESSINGMODE_7BIT;
  hi2c1.Init.DualAddressMode = I2C_DUALADDRESS_DISABLE;
  hi2c1.Init.OwnAddress2 = 0;
  hi2c1.Init.GeneralCallMode = I2C_GENERALCALL_DISABLE;
  hi2c1.Init.NoStretchMode = I2C_NOSTRETCH_DISABLE;
  if (HAL_I2C_Init(&hi2c1) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN I2C1_Init 2 */

  /* USER CODE END I2C1_Init 2 */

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
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOC, GPIO_PIN_13, GPIO_PIN_RESET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOB, GPIO_PIN_1|GPIO_PIN_12|GPIO_PIN_13|GPIO_PIN_14, GPIO_PIN_RESET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOA, GPIO_PIN_8, GPIO_PIN_RESET);

  /*Configure GPIO pin : PC13 */
  GPIO_InitStruct.Pin = GPIO_PIN_13;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

  /*Configure GPIO pins : IR1_Pin IR2_Pin */
  GPIO_InitStruct.Pin = IR1_Pin|IR2_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  /*Configure GPIO pin : PB0 */
  GPIO_InitStruct.Pin = GPIO_PIN_0;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_PULLUP;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

  /*Configure GPIO pins : PB1 PB12 PB13 PB14 */
  GPIO_InitStruct.Pin = GPIO_PIN_1|GPIO_PIN_12|GPIO_PIN_13|GPIO_PIN_14;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

  /*Configure GPIO pin : PA8 */
  GPIO_InitStruct.Pin = GPIO_PIN_8;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  /* USER CODE BEGIN MX_GPIO_Init_2 */

  /* USER CODE END MX_GPIO_Init_2 */
}

/* USER CODE BEGIN 4 */


int32_t HX711_ReadRaw(void)
{
    uint32_t data = 0;
    uint32_t timeout = HAL_GetTick() + 1000;

    // DOUT goes LOW when a conversion is ready.
    while (HAL_GPIO_ReadPin(GPIOB, GPIO_PIN_0) == GPIO_PIN_SET)
    {
        if ((int32_t)(HAL_GetTick() - timeout) >= 0)
            return INT32_MIN;

        HAL_Delay(1);
    }

    // Read 24 bits, MSB first.
    for (int i = 0; i < 24; i++)
    {
        HAL_GPIO_WritePin(GPIOB, GPIO_PIN_1, GPIO_PIN_SET);
        data <<= 1;
        HAL_GPIO_WritePin(GPIOB, GPIO_PIN_1, GPIO_PIN_RESET);

        if (HAL_GPIO_ReadPin(GPIOB, GPIO_PIN_0) == GPIO_PIN_SET)
            data |= 1U;
    }

    // One extra pulse selects Channel A, gain 128.
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_1, GPIO_PIN_SET);
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_1, GPIO_PIN_RESET);

    // Sign-extend the 24-bit two's-complement result.
    if (data & 0x800000U)
        data |= 0xFF000000U;

    return (int32_t)data;
}


void OLED_Command(uint8_t cmd)
{
    uint8_t packet[2];

    packet[0] = 0x00;  // Command control byte
    packet[1] = cmd;

    HAL_I2C_Master_Transmit(
        &hi2c1, OLED_ADDR, packet, 2, HAL_MAX_DELAY);
}

void OLED_Data(uint8_t data)
{
    uint8_t packet[2];

    packet[0] = 0x40;  // Display data control byte
    packet[1] = data;

    HAL_I2C_Master_Transmit(
        &hi2c1, OLED_ADDR, packet, 2, HAL_MAX_DELAY);
}

void OLED_Init(void)
{
    HAL_Delay(100);

    OLED_Command(0xAE); // Display OFF
    OLED_Command(0xD5);
    OLED_Command(0x80);
    OLED_Command(0xA8);
    OLED_Command(0x3F);
    OLED_Command(0xD3);
    OLED_Command(0x00);
    OLED_Command(0x40);
    OLED_Command(0xAD);
    OLED_Command(0x8B); // SH1106 DC-DC ON
    OLED_Command(0xA1); // Segment remap
    OLED_Command(0xC8); // COM scan direction
    OLED_Command(0xDA);
    OLED_Command(0x12);
    OLED_Command(0x81);
    OLED_Command(0x7F);
    OLED_Command(0xD9);
    OLED_Command(0x22);
    OLED_Command(0xDB);
    OLED_Command(0x35);
    OLED_Command(0xA4);
    OLED_Command(0xA6);
    OLED_Command(0xAF); // Display ON

    OLED_Clear();
}

void OLED_Clear(void)
{
    for (uint8_t page = 0; page < 8; page++)
    {
        OLED_Command(0xB0 | page);
        OLED_Command(0x00);
        OLED_Command(0x10);

        for (uint8_t col = 0; col < 128; col++)
        {
            OLED_Data(0x00);
        }
    }
}

void OLED_Test(void)
{
    for (uint8_t page = 0; page < 8; page++)
    {
        OLED_Command(0xB0 | page);
        OLED_Command(0x02); // SH1106 column offset
        OLED_Command(0x10);

        for (uint8_t col = 0; col < 128; col++)
        {
            OLED_Data(0xAA);
        }
    }
}


void OLED_SetPosition(uint8_t page, uint8_t column)
{
    // SH1106 has 132 columns of RAM; this module uses a 2-column offset.
    column += 2;

    OLED_Command(0xB0 | page);
    OLED_Command(0x00 | (column & 0x0F));
    OLED_Command(0x10 | ((column >> 4) & 0x0F));
}

void OLED_WriteChar(char c)
{
    // Simple 5x7 font: digits and uppercase letters.
    static const uint8_t digits[10][5] = {
        {0x3E,0x51,0x49,0x45,0x3E},
        {0x00,0x42,0x7F,0x40,0x00},
        {0x42,0x61,0x51,0x49,0x46},
        {0x21,0x41,0x45,0x4B,0x31},
        {0x18,0x14,0x12,0x7F,0x10},
        {0x27,0x45,0x45,0x45,0x39},
        {0x3C,0x4A,0x49,0x49,0x30},
        {0x01,0x71,0x09,0x05,0x03},
        {0x36,0x49,0x49,0x49,0x36},
        {0x06,0x49,0x49,0x29,0x1E}
    };

    static const uint8_t letters[26][5] = {
        {0x7E,0x11,0x11,0x11,0x7E},
        {0x7F,0x49,0x49,0x49,0x36},
        {0x3E,0x41,0x41,0x41,0x22},
        {0x7F,0x41,0x41,0x22,0x1C},
        {0x7F,0x49,0x49,0x49,0x41},
        {0x7F,0x09,0x09,0x09,0x01},
        {0x3E,0x41,0x49,0x49,0x7A},
        {0x7F,0x08,0x08,0x08,0x7F},
        {0x00,0x41,0x7F,0x41,0x00},
        {0x20,0x40,0x41,0x3F,0x01},
        {0x7F,0x08,0x14,0x22,0x41},
        {0x7F,0x40,0x40,0x40,0x40},
        {0x7F,0x02,0x0C,0x02,0x7F},
        {0x7F,0x04,0x08,0x10,0x7F},
        {0x3E,0x41,0x41,0x41,0x3E},
        {0x7F,0x09,0x09,0x09,0x06},
        {0x3E,0x41,0x51,0x21,0x5E},
        {0x7F,0x09,0x19,0x29,0x46},
        {0x46,0x49,0x49,0x49,0x31},
        {0x01,0x01,0x7F,0x01,0x01},
        {0x3F,0x40,0x40,0x40,0x3F},
        {0x1F,0x20,0x40,0x20,0x1F},
        {0x7F,0x20,0x18,0x20,0x7F},
        {0x63,0x14,0x08,0x14,0x63},
        {0x07,0x08,0x70,0x08,0x07},
        {0x61,0x51,0x49,0x45,0x43}
    };

    uint8_t blank[5] = {0,0,0,0,0};
    const uint8_t *glyph = blank;

    if (c >= '0' && c <= '9')
        glyph = digits[c - '0'];
    else if (c >= 'A' && c <= 'Z')
        glyph = letters[c - 'A'];

    for (uint8_t i = 0; i < 5; i++)
        OLED_Data(glyph[i]);

    OLED_Data(0x00); // Character spacing
}

void OLED_WriteString(const char *str)
{
    while (*str)
        OLED_WriteChar(*str++);
}

void OLED_ShowTextTest(void)
{
    OLED_Clear();

    OLED_SetPosition(1, 0);
    OLED_WriteString("SMART");

    OLED_SetPosition(3, 0);
    OLED_WriteString("ELEVATOR");

    OLED_SetPosition(5, 0);
    OLED_WriteString("OLED WORKING");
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
