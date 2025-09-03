/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Template para atividade de baixo consumo com LoRaWAN
  ******************************************************************************
  * @attention
  *
  * Este código implementa a seguinte lógica:
  * 1. Modo Storage: Ao ligar pela primeira vez, entra em modo Standby (consumo mínimo).
  * 2. Acorda via pino de Wake-Up (botão).
  * 3. Modo Low Power: Entra em modo Stop por 1 hora, acordando com o RTC.
  *
  ******************************************************************************
  */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "adc.h"
#include "gpio.h"
#include "rtc.h"
#include "stm32wlxx_nucleo.h"
#include <stdio.h>
#include "LmHandler.h"
#include "app_lorawan.h"
#include "lora_app.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */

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

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */
/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
float Get_Internal_Temperature(void);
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
  MX_LoRaWAN_Init();
  /* USER CODE BEGIN 2 */
  BSP_LED_Init(LED2); // Inicializa o LED2 para feedback visual

  // --- LÓGICA DO MODO STORAGE ---
  // Verifica se o MCU *NÃO* acordou do modo Standby.
  // Se for o caso, é a primeira vez que o dispositivo está sendo ligado ("cold boot").
  if (__HAL_PWR_GET_FLAG(PWR_FLAG_SB) == RESET)
  {
    HAL_Delay(100); // Garante que o printf seja enviado

    // Limpa todos os flags de Wake-Up antes de dormir
    __HAL_PWR_CLEAR_FLAG(PWR_FLAG_WU);

    // Entra no modo de mais baixo consumo. O MCU só sairá daqui
    // por um evento no pino de Wake-Up (botão).
    HAL_PWR_EnterSTANDBYMode();
  }

  // Se chegamos aqui, é porque o MCU acordou do modo Standby via botão.
  // Limpamos o flag para futuras reinicializações.
  __HAL_PWR_CLEAR_FLAG(PWR_FLAG_SB);

  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE END WHILE */
    MX_LoRaWAN_Process();

    /* USER CODE BEGIN 3 */

    // --- MODO LOW POWER: DORMIR POR 1 HORA ---
   HAL_Delay(100);
   HAL_RTCEx_DeactivateWakeUpTimer(&hrtc);
   if (HAL_RTCEx_SetWakeUpTimer_IT(&hrtc, 3599, RTC_WAKEUPCLOCK_CK_SPRE_16BITS, 0) != HAL_OK)
    {
      Error_Handler();
    }
   HAL_PWR_EnterSTOPMode(PWR_LOWPOWERREGULATOR_ON, PWR_STOPENTRY_WFI);

    // --- O MCU ACORDA AQUI DEPOIS DE 1 HORA E RECOMEÇA O LOOP ---
    SystemClock_Config();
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

  /** Configure LSE Drive Capability
  */
  HAL_PWR_EnableBkUpAccess();
  __HAL_RCC_LSEDRIVE_CONFIG(RCC_LSEDRIVE_LOW);

  /** Configure the main internal regulator output voltage
  */
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE1);

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_LSE|RCC_OSCILLATORTYPE_MSI;
  RCC_OscInitStruct.LSEState = RCC_LSE_ON;
  RCC_OscInitStruct.MSIState = RCC_MSI_ON;
  RCC_OscInitStruct.MSICalibrationValue = RCC_MSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.MSIClockRange = RCC_MSIRANGE_11;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_NONE;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure the SYSCLKSource, HCLK, PCLK1 and PCLK2 clocks dividers
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK3|RCC_CLOCKTYPE_HCLK
                              |RCC_CLOCKTYPE_SYSCLK|RCC_CLOCKTYPE_PCLK1
                              |RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_MSI;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;
  RCC_ClkInitStruct.AHBCLK3Divider = RCC_SYSCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2) != HAL_OK)
  {
    Error_Handler();
  }
}

/* USER CODE BEGIN 4 */

/**
  */
float Get_Internal_Temperature(void)
{
    uint32_t raw_temp;

    HAL_ADCEx_Calibration_Start(&hadc);

    ADC_ChannelConfTypeDef sConfig = {0};
    sConfig.Channel = ADC_CHANNEL_TEMPSENSOR;
    sConfig.Rank = ADC_REGULAR_RANK_1;

    if (HAL_ADC_ConfigChannel(&hadc, &sConfig) != HAL_OK)
    {
      Error_Handler();
    }

    HAL_ADC_Start(&hadc);
    if (HAL_ADC_PollForConversion(&hadc, 100) != HAL_OK) {
        return -273.0f;
    }
    raw_temp = HAL_ADC_GetValue(&hadc);
    HAL_ADC_Stop(&hadc);


    return ( ( (110.0f - 30.0f) * ( (float)raw_temp - (float)(*TEMPSENSOR_CAL1_ADDR) ) ) / \
             ( (float)(*TEMPSENSOR_CAL2_ADDR) - (float)(*TEMPSENSOR_CAL1_ADDR) ) ) + 30.0f;
}

/* USER CODE END 4 */

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */

void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{
  /* USER CODE BEGIN EXTI_IRQ_CALLBACK */

  // Verifique se a interrupção veio do pino do botão
  if (GPIO_Pin == BUTTON_SW1_PIN)
  {
    //lógica para o botão (ex: piscar o LED)
    BSP_LED_Toggle(LED2);
  }


  /* USER CODE END EXTI_IRQ_CALLBACK */
}


/**
  * @brief EXTI line detection callbacks
  * @param GPIO_Pin: Specifies the pins connected EXTI line
  * @retval None
  */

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
    BSP_LED_Toggle(LED2); // Pisca o LED2 para indicar erro fatal
    HAL_Delay(200);
  }
  /* USER CODE END Error_Handler_Debug */
}

#ifdef  USE_FULL_ASSERT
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
