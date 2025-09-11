/* USER CODE BEGIN Header */
/**
 ******************************************************************************
 * @file           : main.c
 * @brief          : Main program body
 ******************************************************************************
 * @attention
 *
 * Copyright (c) 2025 STMicroelectronics.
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
#include "i2c.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "ssd1306.h"
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
#define BATTERY_ADDRESS (0x0B << 1)
#define BATTERY_BUS_HANDLE &hsmbus2
#define BATTERY_BUS_INSTANCE I2C2

#define BATTERY_TEMPERATURE 0x08
#define BATTERY_VOLTAGE 0x09
#define BATTERY_REL_STATE_OF_CHARGE 0x0D
#define BATTERY_CYCLE_COUNT 0x17
#define BATTERY_MANUFACTURE_DATE 0x1B
#define BATTERY_CURRENT 0x0A
#define BATTERY_AVERAGE_CURRENT 0x0B

#define NUMBER_OF_PARAMETERS 7

#define BATTERY_CHECK_PERIOD 1000
#define BATTERY_WATCHDOG 4000 // ms

#define BATTERY_POLLING_PERIOD 2000

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

COM_InitTypeDef BspCOMInit;

/* USER CODE BEGIN PV */
uint8_t parameter_reg[NUMBER_OF_PARAMETERS] =
{ BATTERY_TEMPERATURE, BATTERY_VOLTAGE, BATTERY_CURRENT,
		BATTERY_REL_STATE_OF_CHARGE, BATTERY_CYCLE_COUNT,
		BATTERY_MANUFACTURE_DATE, BATTERY_AVERAGE_CURRENT };
HAL_StatusTypeDef isBatteryReady;
uint8_t txData;
uint8_t rxData[2];

volatile uint8_t battery_data_received_flag = 0;
char lcd_line[64];

union
{
	int16_t int16;
	uint16_t uint16;
} uint16_to_int16_converter;

uint8_t parameter_id = 0;

uint32_t SMBusSoftWatchdog;
uint32_t BatteryCheckSoftTimer;
uint32_t BatteryPollingSoftTimer;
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
	MX_I2C2_SMBUS_Init();
	MX_I2C1_Init();
	/* USER CODE BEGIN 2 */

	ssd1306_Init();

	ssd1306_Fill(Black);
	ssd1306_SetCursor(20, 0);
	ssd1306_WriteString("ufnalski.edu.pl", Font_6x8, White);
	ssd1306_SetCursor(16, 14);
	ssd1306_WriteString("Toshiba notebook", Font_6x8, White);
	ssd1306_SetCursor(25, 28);
	ssd1306_WriteString("battery SMbus", Font_6x8, White);
	ssd1306_UpdateScreen();
	/* USER CODE END 2 */

	/* Initialize COM1 port (115200, 8 bits (7-bit data + 1 stop bit), no parity */
	BspCOMInit.BaudRate = 115200;
	BspCOMInit.WordLength = COM_WORDLENGTH_8B;
	BspCOMInit.StopBits = COM_STOPBITS_1;
	BspCOMInit.Parity = COM_PARITY_NONE;
	BspCOMInit.HwFlowCtl = COM_HWCONTROL_NONE;
	if (BSP_COM_Init(COM1, &BspCOMInit) != BSP_ERROR_NONE)
	{
		Error_Handler();
	}

	/* USER CODE BEGIN BSP */

	/* -- Sample board code to send message over COM1 port ---- */
	printf("Welcome to notebook battery SMBus world!\r\n");

	txData = parameter_reg[parameter_id];
	HAL_SMBUS_Master_Transmit_IT(BATTERY_BUS_HANDLE, BATTERY_ADDRESS, &txData,
			1, SMBUS_FIRST_AND_LAST_FRAME_NO_PEC);

	SMBusSoftWatchdog = HAL_GetTick();
	BatteryCheckSoftTimer = HAL_GetTick();
	BatteryPollingSoftTimer = HAL_GetTick();
	HAL_GPIO_WritePin(RED_LED_GPIO_Port, RED_LED_Pin, GPIO_PIN_RESET);

	/* USER CODE END BSP */

	/* Infinite loop */
	/* USER CODE BEGIN WHILE */
	while (1)
	{

		if (HAL_GetTick() - BatteryCheckSoftTimer > BATTERY_CHECK_PERIOD)
		{
			BatteryCheckSoftTimer = HAL_GetTick();
			if (HAL_OK == HAL_SMBUS_IsDeviceReady(BATTERY_BUS_HANDLE,
			BATTERY_ADDRESS, 1, BATTERY_CHECK_PERIOD))
			{
				SMBusSoftWatchdog = HAL_GetTick();
			}
		}

		if (HAL_GetTick() - SMBusSoftWatchdog > BATTERY_WATCHDOG)
		{
			printf("Battery watchdog in action! :(\r\n");
			HAL_GPIO_WritePin(RED_LED_GPIO_Port, RED_LED_Pin, GPIO_PIN_SET);
			MX_I2C2_SMBUS_Init();
			SMBusSoftWatchdog = HAL_GetTick();
			battery_data_received_flag = 0;
			txData = parameter_reg[parameter_id];
			HAL_SMBUS_Master_Transmit_IT(BATTERY_BUS_HANDLE, BATTERY_ADDRESS,
					&txData, 1, SMBUS_FIRST_AND_LAST_FRAME_NO_PEC);
		}

		if ((battery_data_received_flag == 1)
				&& (HAL_GetTick() - BatteryPollingSoftTimer
						> BATTERY_POLLING_PERIOD))
		{
			battery_data_received_flag = 0;
			BatteryPollingSoftTimer = HAL_GetTick();

			HAL_GPIO_TogglePin(BLUE_LED_GPIO_Port, BLUE_LED_Pin);

			switch (parameter_id)
			{
			case 0:
				sprintf(lcd_line, "Temp.: %.1f deg. C         \r\n",
						(float) ((uint16_t) rxData[0]
								| ((uint16_t) rxData[1]) << 8) / 10.0f
								- 273.1f);
				break;
			case 1:
				sprintf(lcd_line, "Voltage: %.3f V           \r\n",
						(float) ((uint16_t) rxData[0]
								| ((uint16_t) rxData[1]) << 8) / 1000.0f);
				break;
			case 2:
				uint16_to_int16_converter.uint16 = (uint16_t) rxData[0]
						| ((uint16_t) rxData[1]) << 8;
				sprintf(lcd_line, "Current: %d mA         \r\n",
						uint16_to_int16_converter.int16);
				break;
			case 3:
				sprintf(lcd_line, "Relative SoC: %d%%          \r\n",
						(uint16_t) rxData[0] | ((uint16_t) rxData[1]) << 8);
				break;
			case 4:
				sprintf(lcd_line, "Cycle count: %d            \r\n",
						(uint16_t) rxData[0] | ((uint16_t) rxData[1]) << 8);
				break;
			case 5:
				sprintf(lcd_line, "Mfg. year: %d           \r\n",
						((((uint16_t) rxData[0] | ((uint16_t) rxData[1]) << 8)
								>> 9) & 0x7F) + 1980);
				break;
			case 6:
				uint16_to_int16_converter.uint16 = (uint16_t) rxData[0]
						| ((uint16_t) rxData[1]) << 8;
				sprintf(lcd_line, "Current_AVG: %d mA         \r\n",
						uint16_to_int16_converter.int16);
				// Smart Battery Data Specification states 1 min but for my DUT it behaves more like 10 s rolling average
				break;
			default:
				__NOP();
			}

			printf("%s", lcd_line);
			ssd1306_SetCursor(2, 50);
			ssd1306_WriteString(lcd_line, Font_6x8, White);
			ssd1306_UpdateScreen();

			parameter_id++;
			parameter_id %= NUMBER_OF_PARAMETERS;
			txData = parameter_reg[parameter_id];
			HAL_SMBUS_Master_Transmit_IT(BATTERY_BUS_HANDLE, BATTERY_ADDRESS,
					&txData, 1, SMBUS_FIRST_AND_LAST_FRAME_NO_PEC);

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
	RCC_OscInitTypeDef RCC_OscInitStruct =
	{ 0 };
	RCC_ClkInitTypeDef RCC_ClkInitStruct =
	{ 0 };

	/** Configure the main internal regulator output voltage
	 */
	HAL_PWREx_ControlVoltageScaling(PWR_REGULATOR_VOLTAGE_SCALE1);

	/** Initializes the RCC Oscillators according to the specified parameters
	 * in the RCC_OscInitTypeDef structure.
	 */
	RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
	RCC_OscInitStruct.HSIState = RCC_HSI_ON;
	RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
	RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
	RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSI;
	RCC_OscInitStruct.PLL.PLLM = RCC_PLLM_DIV4;
	RCC_OscInitStruct.PLL.PLLN = 85;
	RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV2;
	RCC_OscInitStruct.PLL.PLLQ = RCC_PLLQ_DIV2;
	RCC_OscInitStruct.PLL.PLLR = RCC_PLLR_DIV2;
	if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
	{
		Error_Handler();
	}

	/** Initializes the CPU, AHB and APB buses clocks
	 */
	RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK | RCC_CLOCKTYPE_SYSCLK
			| RCC_CLOCKTYPE_PCLK1 | RCC_CLOCKTYPE_PCLK2;
	RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
	RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV2;
	RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;
	RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

	if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2) != HAL_OK)
	{
		Error_Handler();
	}
}

/* USER CODE BEGIN 4 */
void HAL_SMBUS_MasterTxCpltCallback(SMBUS_HandleTypeDef *hsmbus)
{
	if (hsmbus->Instance == BATTERY_BUS_INSTANCE)
	{
		HAL_SMBUS_Master_Receive_IT(BATTERY_BUS_HANDLE, BATTERY_ADDRESS, rxData,
				2, SMBUS_FIRST_AND_LAST_FRAME_NO_PEC);
	}
}

void HAL_SMBUS_MasterRxCpltCallback(SMBUS_HandleTypeDef *hsmbus)
{
	if (hsmbus->Instance == BATTERY_BUS_INSTANCE)
	{
		battery_data_received_flag = 1;
	}
}
/* USER CODE END 4 */

/* USER CODE BEGIN Header */
/**
 ******************************************************************************
 * @file           : main.c
 * @brief          : Main program body
 ******************************************************************************
 * @attention
 *
 * Copyright (c) 2025 STMicroelectronics.
 * All rights reserved.
 *
 * This software is licensed under terms that can be found in the LICENSE file
 * in the root directory of this software component.
 * If no LICENSE file comes with this software, it is provided AS-IS.
 *
 ******************************************************************************
 */
/* USER CODE END Header */

/**
 * @}
 */

/**
 * @}
 */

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
