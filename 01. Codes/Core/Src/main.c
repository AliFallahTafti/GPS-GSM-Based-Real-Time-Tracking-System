/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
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
/* Includes ------------------------------------------------------------------*/
#include "main.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include <string.h>
#include <stdio.h>
#include "EEPROM.h"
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

I2C_HandleTypeDef hi2c2;

IWDG_HandleTypeDef hiwdg;

UART_HandleTypeDef huart1;
UART_HandleTypeDef huart2;
UART_HandleTypeDef huart3;
DMA_HandleTypeDef hdma_usart3_rx;

/* USER CODE BEGIN PV */
char ATcommand[500];
char rx_buffer[500] ;
char get_buffer[100] ;

char mobileNumber[PHONENUMBERLENGTH];
char IdNumber[IDLENGTH];

char apn[20] ;// hamrah =mcinet /// irancell =mtnirancell // rightel=RighTel
char apnNum[APNLENGTH];

char urlPost[]="http://213.233.184.186:3000/ingest"; //to be changed
char urlGet[]="http://test.micronik.ir/gprs/php/status.php?status=1";

uint8_t numOfSet=5; //Number of trying to set up sim
uint8_t numOfSet1=3; //Number of trying to set up sim
uint8_t initWait=3; // seconds to wait in the begin
uint8_t sleepthre=30; // threshold to determine sleep.
uint8_t wdgTimer=30; // Seconds timer.

char payload[800];
char smsPayload[2000];
char EEpromPayload[6000];

int numOfWk;
int EEpromIn;
uint8_t sleepCplt;
uint8_t EEtime[3];

uint8_t failAttempts;
uint8_t rxCplt;
int rate;
int defaultRate=10; // if Http get is failed then default rate is set.
uint8_t smsDwn=200; //sms down sampling
char check;
char charVal[32];
uint8_t Rxdata[700];
char Txdata[700];
char GPS_Payyload[100];
static int Msgindex;
char *ptr;
uint8_t Hours,Min,Sec,deglon,deglat;
float Latitude,Longitude,time, EElong,EElat;

uint32_t battStage;
float battVolt;
float adc_ref=3.3;
int adc_bit=4096;

typedef struct gpsData{
	uint8_t Hours;
	uint8_t Min;
	uint8_t Sec;
	float Latitude;
	float Longitude;
} gpsData;

uint8_t sampleNumber;
uint8_t nSrc,nSrc0;
DMA_BUFFER gpsData gpsDatas[BLOCKSIZE];
DMA_BUFFER gpsData gpsDatasEEprom[BLOCKSIZE];

char uart1_rx_temp ;
char uart1_rx_buffer[RX_BUFFER_SIZE] = {'\0'};
uint8_t uart1_rx_index = 0;

uint8_t wdgRst=0;
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_USART1_UART_Init(void);
static void MX_DMA_Init(void);
static void MX_USART2_UART_Init(void);
static void MX_USART3_UART_Init(void);
static void MX_I2C2_Init(void);
static void MX_IWDG_Init(void);
static void MX_ADC1_Init(void);
/* USER CODE BEGIN PFP */
int simSleep();
int simWakeup();
int setupSim();
int sendMessage();
int configGPRS();
int httpPostSingle();
int httpPostDouble();
int getLocation();
int getPhon();
int getId();
int getApn();
void makePayload();
void chooseApn();
void checkResetFlag();
void makePayloadSMS();
void configNeo();
void makeEEPayload();
void setRate();
void checkWatchDog();
void batteryCalibration();
void send_string(char *msg);
void get_answer(void);
void rx_buffer_clear(void);
uint8_t send_AT_command(char *command, char *GSM_received_answer, uint16_t timeout);
uint8_t GSM_send_message(char *msg, char *number);
uint8_t GSM_init (void);
uint8_t GPRS_Init(char* apn);
uint8_t httpGet(char* url);
uint8_t initHttp();
uint8_t postPayload();
uint8_t termHttp();
/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
void print(char* str)
{
	if(DEBUG_EN & EN){
		HAL_UART_Transmit(&huart1,(uint8_t *)str, strlen(str), 100);
	}
}


#define PUTCHAR_PROTOTYPE int __io_putchar(int ch)

PUTCHAR_PROTOTYPE
{
  /* Place your implementation of fputc here */
  /* e.g. write a character to the USART1 and Loop until the end of transmission */
  HAL_UART_Transmit(&huart1, (uint8_t *)&ch, 1, 0xFFFF);



  return ch;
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
  MX_USART1_UART_Init();
  MX_DMA_Init();
  MX_USART2_UART_Init();
  MX_USART3_UART_Init();
  MX_I2C2_Init();
  MX_IWDG_Init();
  MX_ADC1_Init();
  /* USER CODE BEGIN 2 */
  //Check watchdog num of wakeup
  checkWatchDog();

  //Enable LED
  HAL_GPIO_WritePin(GPIOB, LED_Pin, GPIO_PIN_SET);

  //Enable Modules
  print("\r\n*************\r\n*GPS Tracker*\r\n*************\r\n");
  HAL_GPIO_WritePin(GPIOB, Sim_Enable_Pin, GPIO_PIN_SET);
  HAL_GPIO_WritePin(GPIOA, NEO_Enable_Pin, GPIO_PIN_SET);
  //Reset Modules
  HAL_GPIO_WritePin(GPIOA, Sim_Reset_Pin, GPIO_PIN_RESET);
  HAL_Delay(100);
  HAL_GPIO_WritePin(GPIOA, Sim_Reset_Pin, GPIO_PIN_SET);

  //  configNeo();
  HAL_UART_Receive_DMA(&huart3, (uint8_t*)Rxdata, RX_GPSBUFFER_SIZE);

  //Parameter Initialization
  sampleNumber=0;
  nSrc=0;
  nSrc0=0;
  numOfWk=1;
  EEpromIn=0;
  sleepCplt=0;
  rxCplt=0;
  failAttempts=0;
  rate=defaultRate;
  EEPROM_Write_NUM(INFOPAGE-2,0,rate);

  //Check reset flag
  checkResetFlag();
  HAL_IWDG_Refresh(&hiwdg);

  //Setup sim800
  for (int i=0; i<numOfSet;++i){
  	  if(GSM_init()==0){
    	  print("Setup sim is OK\r\n");
  		  break;
  	  }
  	  print("Retry setup sim...\r\n");
  	  HAL_IWDG_Refresh(&hiwdg);
  	  HAL_Delay(100);
   }
  HAL_IWDG_Refresh(&hiwdg);
  //GPRS Config
   for (int i=0; i<numOfSet;++i){
  	  if(GPRS_Init(apn)==0){
  		  print("GPRS Config is OK\r\n");
  		  break;
  	  }
  	  print("Retry Config GPRS...\r\n");
  	  HAL_IWDG_Refresh(&hiwdg);
  	  HAL_Delay(100);
  }
  HAL_IWDG_Refresh(&hiwdg);
//  for (int i=0;i<numOfSet;++i){
//		  if(httpGet(urlGet)==0){
//		      HAL_UART_Transmit(&huart1,(uint8_t *)get_buffer, strlen(get_buffer), 100);
////	//      chooseRate(); //the rate should be deleted
//		      EEPROM_Write_NUM(INFOPAGE-2,0,rate);
//		      break;
//		  }
//	  	  print("Retrying to get\r\n");
//		  HAL_IWDG_Refresh(&hiwdg);
//		  if((i+1)==numOfSet){
//			  print("Default rate is set\r\n");
//			  rate=defaultRate;
//			  EEPROM_Write_NUM(INFOPAGE-2,0,rate);
//		  }
//  }
//  HAL_IWDG_Refresh(&hiwdg);

  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
	  if(rxCplt==1){
	  		/// if we want to reset by watchdog at invalid GPS comment this
		    HAL_IWDG_Refresh(&hiwdg);
		    rxCplt=0;
	  }
	  if(sleepCplt==1){ // DMA Buffer is filled and the rate is more than threshold.
		  sleepCplt=0;
		  if((int)((numOfWk+1)*wdgTimer)%(rate)!=0){
			  ++numOfWk;

			  //save configurations EEprom
			  EEPROM_Write_NUM (INFOPAGE, IDLENGTH+APNLENGTH, numOfWk);
			  //Led is Off
			  HAL_GPIO_WritePin(GPIOB, LED_Pin, GPIO_PIN_RESET);
			  //disable modules
			  HAL_GPIO_WritePin(GPIOB, Sim_Enable_Pin, GPIO_PIN_RESET);
			  HAL_GPIO_WritePin(GPIOA, NEO_Enable_Pin, GPIO_PIN_RESET);

			  //sleep micro
			  print("Going to sleep\r\n");
			  HAL_SuspendTick();
			  HAL_PWR_EnterSTOPMode(PWR_LOWPOWERREGULATOR_ON, PWR_STOPENTRY_WFI);
		  }else if(nSrc==0){ // After waking up module should send only one sample.
				if(getLocation()!=2){
					nSrc++;
					numOfWk=1;
				}
		  		EEPROM_Write_NUM (INFOPAGE, IDLENGTH+APNLENGTH, numOfWk);
		  }
	  }
	  if(nSrc>0){
		  // battery read
		  HAL_ADC_Start(&hadc1);
		  HAL_ADC_PollForConversion(&hadc1, 100);
		  battStage=HAL_ADC_GetValue(&hadc1);
		  HAL_ADC_Stop(&hadc1);
		  batteryCalibration();

  		  HAL_IWDG_Refresh(&hiwdg);
  		  nSrc0=0;
  		  //Copy Blocked Data for EEprom.
		  while(nSrc0<nSrc){
			  gpsDatasEEprom[nSrc0].Hours=gpsDatas[nSrc0].Hours;
			  gpsDatasEEprom[nSrc0].Min=gpsDatas[nSrc0].Min;
			  gpsDatasEEprom[nSrc0].Sec=gpsDatas[nSrc0].Sec;
			  gpsDatasEEprom[nSrc0].Longitude=gpsDatas[nSrc0].Longitude;
			  gpsDatasEEprom[nSrc0].Latitude=gpsDatas[nSrc0].Latitude;
			  nSrc0++;
		  }
		  //Make Payload for Http post.
	  		 makePayload();
	  		 nSrc=0;
			   // wake up sim
//			  simWakeup();

	  		 for (int i=0;i<numOfSet;++i){// post data on web server
	  			 if(httpPostDouble(urlPost,payload)==0){
	  				 print("HTTP Post is OK\r\n");
	  				HAL_IWDG_Refresh(&hiwdg);
	  		   	     break;
	  			 }
	  			 print("Retrying to post\r\n");
	  			 HAL_IWDG_Refresh(&hiwdg);
	  		     if((i+1)==numOfSet){
						  if(EEpromIn==INFOPAGE-2){
							EEpromIn=0;
						  }// save data in EEprom
	  					 makeEEPayload();
	  				     EEPROM_Write_NUM (INFOPAGE,IDLENGTH+APNLENGTH+4,EEpromIn);

	  				     if(rate<sleepthre){
		  				     //Reset Modules
							 HAL_GPIO_WritePin(GPIOB, Sim_Enable_Pin, GPIO_PIN_RESET);
							 HAL_Delay(10000);
							 HAL_GPIO_WritePin(GPIOB, Sim_Enable_Pin, GPIO_PIN_SET);


	  				     //Reset sim800
//	  				     HAL_GPIO_WritePin(GPIOA, Sim_Reset_Pin, GPIO_PIN_RESET);
//	  				     HAL_Delay(100);
//	  				     failAttempts++;
//	  				     if((failAttempts==MAXFAILATTMETS)&&(rate<sleepthre)){ // if more than 5 times we fail to send data device reset
//	  				    	HAL_Delay(30000);
//	  				     }
//	  				     HAL_GPIO_WritePin(GPIOA, Sim_Reset_Pin, GPIO_PIN_SET);
//	  				     HAL_Delay(6000);
	  				     //Setup sim800
	  				     for (int i=0; i<numOfSet1;++i){
	  				   	    if(GSM_init()==0){
	  				     	    print("Setup sim is OK\r\n");
	  				   		    break;
	  				   	    }
	  				   	    print("Retry setup sim...\r\n");
	  				   	    HAL_Delay(100);
	  				     }
	  				     HAL_IWDG_Refresh(&hiwdg);

	  				     //GPRS Config
	  				     for (int i=0; i<numOfSet1;++i){
	  				   	    if(GPRS_Init(apn)==0){
	  				   		    print("GPRS Config is OK\r\n");
	  				   		    break;
	  				   	  }
	  				   	  print("Retry Config GPRS...\r\n");
	  				   	  HAL_Delay(100);
	  				      }
	  				      HAL_IWDG_Refresh(&hiwdg);
	  				     }
	  			   }
	  		}
	  		 //0.6*PAGE_NUM
		  		if(EEpromIn>0.6*PAGE_NUM){
		  			 makePayloadSMS();
		  			 HAL_IWDG_Refresh(&hiwdg);
		  		}

//	  		for (int i=0;i<numOfSet;++i){
//	  			if(httpGet(urlGet,30000)==0){
//	  				  HAL_UART_Transmit(&huart1,(uint8_t *)get_buffer, strlen(get_buffer), 100);
//////	//      chooseRate(); //the rate should be deleted
//	  				  rate=defaultRate;
//	  				  EEPROM_Write_NUM(INFOPAGE-2,0,rate);
//	  				  break;
//	  			}
//		  	  	print("Retrying to get\r\n");
//		  		HAL_IWDG_Refresh(&hiwdg);
//	  			if((i+1)==numOfSet){
//	  				print("Default rate is set");
//	  				rate=defaultRate;
//	  				EEPROM_Write_NUM(INFOPAGE-2,0,rate);
//	  			}
//	  		}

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

  /** Configure the main internal regulator output voltage
  */
  HAL_PWREx_ControlVoltageScaling(PWR_REGULATOR_VOLTAGE_SCALE1);

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI|RCC_OSCILLATORTYPE_LSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSIDiv = RCC_HSI_DIV1;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.LSIState = RCC_LSI_ON;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_NONE;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_HSI;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_0) != HAL_OK)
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
  hadc1.Init.ClockPrescaler = ADC_CLOCK_ASYNC_DIV1;
  hadc1.Init.Resolution = ADC_RESOLUTION_12B;
  hadc1.Init.DataAlign = ADC_DATAALIGN_RIGHT;
  hadc1.Init.ScanConvMode = ADC_SCAN_DISABLE;
  hadc1.Init.EOCSelection = ADC_EOC_SINGLE_CONV;
  hadc1.Init.LowPowerAutoWait = DISABLE;
  hadc1.Init.LowPowerAutoPowerOff = DISABLE;
  hadc1.Init.ContinuousConvMode = DISABLE;
  hadc1.Init.NbrOfConversion = 1;
  hadc1.Init.ExternalTrigConv = ADC_SOFTWARE_START;
  hadc1.Init.ExternalTrigConvEdge = ADC_EXTERNALTRIGCONVEDGE_NONE;
  hadc1.Init.DMAContinuousRequests = DISABLE;
  hadc1.Init.Overrun = ADC_OVR_DATA_PRESERVED;
  hadc1.Init.SamplingTimeCommon1 = ADC_SAMPLETIME_12CYCLES_5;
  hadc1.Init.SamplingTimeCommon2 = ADC_SAMPLETIME_1CYCLE_5;
  hadc1.Init.OversamplingMode = DISABLE;
  hadc1.Init.TriggerFrequencyMode = ADC_TRIGGER_FREQ_HIGH;
  if (HAL_ADC_Init(&hadc1) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure Regular Channel
  */
  sConfig.Channel = ADC_CHANNEL_6;
  sConfig.Rank = ADC_REGULAR_RANK_1;
  sConfig.SamplingTime = ADC_SAMPLINGTIME_COMMON_1;
  if (HAL_ADC_ConfigChannel(&hadc1, &sConfig) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN ADC1_Init 2 */

  /* USER CODE END ADC1_Init 2 */

}

/**
  * @brief I2C2 Initialization Function
  * @param None
  * @retval None
  */
static void MX_I2C2_Init(void)
{

  /* USER CODE BEGIN I2C2_Init 0 */

  /* USER CODE END I2C2_Init 0 */

  /* USER CODE BEGIN I2C2_Init 1 */

  /* USER CODE END I2C2_Init 1 */
  hi2c2.Instance = I2C2;
  hi2c2.Init.Timing = 0x0010061A;
  hi2c2.Init.OwnAddress1 = 0;
  hi2c2.Init.AddressingMode = I2C_ADDRESSINGMODE_7BIT;
  hi2c2.Init.DualAddressMode = I2C_DUALADDRESS_DISABLE;
  hi2c2.Init.OwnAddress2 = 0;
  hi2c2.Init.OwnAddress2Masks = I2C_OA2_NOMASK;
  hi2c2.Init.GeneralCallMode = I2C_GENERALCALL_DISABLE;
  hi2c2.Init.NoStretchMode = I2C_NOSTRETCH_DISABLE;
  if (HAL_I2C_Init(&hi2c2) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure Analogue filter
  */
  if (HAL_I2CEx_ConfigAnalogFilter(&hi2c2, I2C_ANALOGFILTER_ENABLE) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure Digital filter
  */
  if (HAL_I2CEx_ConfigDigitalFilter(&hi2c2, 0) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN I2C2_Init 2 */

  /* USER CODE END I2C2_Init 2 */

}

/**
  * @brief IWDG Initialization Function
  * @param None
  * @retval None
  */
static void MX_IWDG_Init(void)
{

  /* USER CODE BEGIN IWDG_Init 0 */

  /* USER CODE END IWDG_Init 0 */

  /* USER CODE BEGIN IWDG_Init 1 */

  /* USER CODE END IWDG_Init 1 */
  hiwdg.Instance = IWDG;
  hiwdg.Init.Prescaler = IWDG_PRESCALER_256;
  hiwdg.Init.Window = 4095;
  hiwdg.Init.Reload = 4095;
  if (HAL_IWDG_Init(&hiwdg) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN IWDG_Init 2 */

  /* USER CODE END IWDG_Init 2 */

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
  huart1.Init.OneBitSampling = UART_ONE_BIT_SAMPLE_DISABLE;
  huart1.Init.ClockPrescaler = UART_PRESCALER_DIV1;
  huart1.AdvancedInit.AdvFeatureInit = UART_ADVFEATURE_NO_INIT;
  if (HAL_UART_Init(&huart1) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_UARTEx_SetTxFifoThreshold(&huart1, UART_TXFIFO_THRESHOLD_1_8) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_UARTEx_SetRxFifoThreshold(&huart1, UART_RXFIFO_THRESHOLD_1_8) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_UARTEx_DisableFifoMode(&huart1) != HAL_OK)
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
  huart2.Init.OneBitSampling = UART_ONE_BIT_SAMPLE_DISABLE;
  huart2.Init.ClockPrescaler = UART_PRESCALER_DIV1;
  huart2.AdvancedInit.AdvFeatureInit = UART_ADVFEATURE_NO_INIT;
  if (HAL_UART_Init(&huart2) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_UARTEx_SetTxFifoThreshold(&huart2, UART_TXFIFO_THRESHOLD_1_8) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_UARTEx_SetRxFifoThreshold(&huart2, UART_RXFIFO_THRESHOLD_1_8) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_UARTEx_DisableFifoMode(&huart2) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN USART2_Init 2 */

  /* USER CODE END USART2_Init 2 */

}

/**
  * @brief USART3 Initialization Function
  * @param None
  * @retval None
  */
static void MX_USART3_UART_Init(void)
{

  /* USER CODE BEGIN USART3_Init 0 */

  /* USER CODE END USART3_Init 0 */

  /* USER CODE BEGIN USART3_Init 1 */

  /* USER CODE END USART3_Init 1 */
  huart3.Instance = USART3;
  huart3.Init.BaudRate = 9600;
  huart3.Init.WordLength = UART_WORDLENGTH_8B;
  huart3.Init.StopBits = UART_STOPBITS_1;
  huart3.Init.Parity = UART_PARITY_NONE;
  huart3.Init.Mode = UART_MODE_TX_RX;
  huart3.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart3.Init.OverSampling = UART_OVERSAMPLING_16;
  huart3.Init.OneBitSampling = UART_ONE_BIT_SAMPLE_DISABLE;
  huart3.Init.ClockPrescaler = UART_PRESCALER_DIV1;
  huart3.AdvancedInit.AdvFeatureInit = UART_ADVFEATURE_NO_INIT;
  if (HAL_UART_Init(&huart3) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN USART3_Init 2 */

  /* USER CODE END USART3_Init 2 */

}

/**
  * Enable DMA controller clock
  */
static void MX_DMA_Init(void)
{

  /* DMA controller clock enable */
  __HAL_RCC_DMA1_CLK_ENABLE();

  /* DMA interrupt init */
  /* DMA1_Channel1_IRQn interrupt configuration */
  HAL_NVIC_SetPriority(DMA1_Channel1_IRQn, 0, 0);
  HAL_NVIC_EnableIRQ(DMA1_Channel1_IRQn);

}

/**
  * @brief GPIO Initialization Function
  * @param None
  * @retval None
  */
static void MX_GPIO_Init(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};

  /* GPIO Ports Clock Enable */
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();
  __HAL_RCC_GPIOD_CLK_ENABLE();

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(Sim_Reset_GPIO_Port, Sim_Reset_Pin, GPIO_PIN_SET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOA, Sim_DTR_Pin|NEO_Enable_Pin|EXT0_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOB, LED_Pin|EEProm_WP_Pin|Sim_Enable_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPS0_GPIO_Port, GPS0_Pin, GPIO_PIN_SET);

  /*Configure GPIO pins : Sim_Reset_Pin Sim_DTR_Pin NEO_Enable_Pin EXT0_Pin */
  GPIO_InitStruct.Pin = Sim_Reset_Pin|Sim_DTR_Pin|NEO_Enable_Pin|EXT0_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  /*Configure GPIO pin : Sim_RING_Pin */
  GPIO_InitStruct.Pin = Sim_RING_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_IT_RISING;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(Sim_RING_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pins : LED_Pin EEProm_WP_Pin Sim_Enable_Pin */
  GPIO_InitStruct.Pin = LED_Pin|EEProm_WP_Pin|Sim_Enable_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

  /*Configure GPIO pin : GPS0_Pin */
  GPIO_InitStruct.Pin = GPS0_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPS0_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pin : TimePulse_Pin */
  GPIO_InitStruct.Pin = TimePulse_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_IT_RISING;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(TimePulse_GPIO_Port, &GPIO_InitStruct);

  /* EXTI interrupt init*/
  HAL_NVIC_SetPriority(EXTI4_15_IRQn, 0, 0);
  HAL_NVIC_EnableIRQ(EXTI4_15_IRQn);

}

/* USER CODE BEGIN 4 */
//int simSleep(){
//	  int sendTime=100;
//	  int receiveTime=100;
//
//	  sprintf(ATcommand,"AT+CSCLK=1\r\n");
//	  HAL_UART_Transmit(&huart2,(uint8_t *)ATcommand,strlen(ATcommand),sendTime);
//	  HAL_UART_Receive (&huart2, (uint8_t *)rx_buffer, 100, receiveTime);
//	  HAL_Delay(1000);
//	  HAL_UART_Transmit(&huart1,(uint8_t *)rx_buffer, 100, sendTime);
//
//	  HAL_GPIO_WritePin(GPIOA, Sim_DTR_Pin, GPIO_PIN_SET);
//	  HAL_Delay(100);
//	  print("Sim is sleep\r\n");
//      if(!strstr(rx_buffer,"OK")){
//    	 memset(rx_buffer,0,sizeof(rx_buffer));
//	     return 1;
//	  }
//	  memset(rx_buffer,0,sizeof(rx_buffer));
//	  return 0;
//}
//int simWakeup(){
//	  HAL_GPIO_WritePin(GPIOA, Sim_DTR_Pin, GPIO_PIN_RESET);
//	  HAL_Delay(100);
//	  print("Sim is waked up\r\n");
//	  return 0;
//}
//
//void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin){
//	if(GPIO_Pin==Sim_RING_Pin){
//		  print("Phone is ringing\r\n");
//	}
//}
//int setupSim(){ //0 sending at is ok//1 sending at is not ok
//   	  int sendTime=100;
//   	  int receiveTime=100;
//	  sprintf(ATcommand,"AT\r\n");
//	  HAL_UART_Transmit(&huart2,(uint8_t *)ATcommand,strlen(ATcommand),sendTime);
//	  HAL_UART_Receive (&huart2, (uint8_t *)rx_buffer, 100, receiveTime);
//	  HAL_Delay(1000);
//	  HAL_UART_Transmit(&huart1,(uint8_t *)rx_buffer, 100, sendTime);
//
//      if(strstr(rx_buffer,"OK")){
//    	 memset(rx_buffer,0,sizeof(rx_buffer));
//	     return 0;
//	  }
//	  memset(rx_buffer,0,sizeof(rx_buffer));
//	  return 1;
//}
//int sendMessage(char* phonenumber ,char* message){ // 0- No Problem //1- CMGF error// 2- CMGS error
//	  int sendTime=100;
//	  int receiveTime=100;
//	  sprintf(ATcommand,"AT+CMGF=1\r\n");
//	  HAL_UART_Transmit(&huart2,(uint8_t *)ATcommand,strlen(ATcommand),sendTime);
//	  HAL_UART_Receive (&huart2,(uint8_t *)rx_buffer, 100, receiveTime);
//	  HAL_Delay(1000);
//	  HAL_UART_Transmit(&huart1,(uint8_t *)rx_buffer, 100, sendTime);
//
//      if(!strstr(rx_buffer,"OK")){
//    	 memset(rx_buffer,0,sizeof(rx_buffer));
//	     return 1;
//	  }
//	  memset(rx_buffer,0,sizeof(rx_buffer));
//
//	  sprintf(ATcommand,"AT+CMGS=\"%s\"\r\n",phonenumber);
//	  HAL_UART_Transmit(&huart2,(uint8_t *)ATcommand,strlen(ATcommand),sendTime);
//	  HAL_UART_Receive (&huart2, (uint8_t *)rx_buffer, 28, 30000);
//	  HAL_Delay(1000);
//	  HAL_UART_Transmit(&huart1,(uint8_t *)rx_buffer, 100, sendTime);
//
//	  memset(rx_buffer,0,sizeof(rx_buffer));
//
//	  sprintf(ATcommand,"%s%c",message,0x1a);
//	  HAL_UART_Transmit(&huart2,(uint8_t *)ATcommand,strlen(ATcommand),sendTime);
//	  HAL_UART_Receive (&huart2,(uint8_t *) rx_buffer, 160, 10000);
//	  HAL_Delay(1000);
//	  HAL_UART_Transmit(&huart1,(uint8_t *)rx_buffer, 160, sendTime);
//
//	  memset(rx_buffer,0,sizeof(rx_buffer));
//	  return 0;
//}
int httpPostDouble(char* url ,char* payload){
	int EEpromSent;
	if(initHttp(url)==1){
		return 1;
	}

	print("Sending pay\r\n");
	print(payload);
	if(postPayload(payload)==1){
		return 1;
	}

	 // UPDATE PAYLOAD
	if(EEpromIn!=0){
		if(EEpromIn>BLOCKSIZE){
			EEpromSent=BLOCKSIZE;
		}else{
			EEpromSent=EEpromIn;
		}

		sprintf(EEpromPayload,"temp=%s#%f#",IdNumber,battVolt);
		for (int i=(EEpromIn-1);i>=(EEpromIn-EEpromSent);i--){
			sprintf(charVal,"%d",i);
			print(charVal);
			EElong=EEPROM_Read_NUM(i, 3);
			EElat=EEPROM_Read_NUM(i, 7);
			sprintf(charVal,"(%f-%f)",EElong,EElat);
			strcat(EEpromPayload,charVal);
		}

		strcat(EEpromPayload,"&hum=");
		for (int i=(EEpromIn-1);i>=(EEpromIn-EEpromSent);i--){
			EEPROM_Read(i, 0, EEtime, 3);
			sprintf(charVal,"(%u:%u:%u)",EEtime[0],EEtime[1],EEtime[2]);
			strcat(EEpromPayload,charVal);
		}
		print("Sending EE\r\n");
		print(EEpromPayload);

	    strcat(EEpromPayload,"*");
		if(postPayload(EEpromPayload)==1){
			return 1;
		}
		EEpromIn=EEpromIn-EEpromSent;
		EEPROM_Write_NUM (INFOPAGE,IDLENGTH+APNLENGTH+4,EEpromIn);
	}
	print("EE sent");
	if(termHttp()==1){
		return 1;
	}
	return 0;
}
//int httpPostSingle(char* url ,char* payload, int timeout){
//	  int sendTime=100;
//	  int receiveTime=100;
//	  sprintf(ATcommand,"AT+HTTPTERM\r\n");
//	  HAL_UART_Transmit(&huart2,(uint8_t *)ATcommand,strlen(ATcommand),sendTime);
//	  HAL_UART_Receive (&huart2,(uint8_t *)rx_buffer, 100, receiveTime);
//
//	  sprintf(ATcommand,"AT+HTTPINIT\r\n");
//	  HAL_UART_Transmit(&huart2,(uint8_t *)ATcommand,strlen(ATcommand),sendTime);
//	  HAL_UART_Receive (&huart2,(uint8_t *)rx_buffer, 100, receiveTime);
//	  HAL_Delay(1000);
//	  HAL_UART_Transmit(&huart1,(uint8_t *)rx_buffer, 100, sendTime);
//	  if(!strstr(rx_buffer,"OK")){
//		 memset(rx_buffer,0,sizeof(rx_buffer));
//			 return 1;
//	  }
//	  memset(rx_buffer,0,sizeof(rx_buffer));
//
//	  sprintf(ATcommand,"AT+HTTPPARA=\"CID\",1\r\n");
//	  HAL_UART_Transmit(&huart2,(uint8_t *)ATcommand,strlen(ATcommand),sendTime);
//	  HAL_UART_Receive (&huart2,(uint8_t *)rx_buffer, 100, receiveTime);
//	  if(!strstr(rx_buffer,"OK")){
//		 memset(rx_buffer,0,sizeof(rx_buffer));
//			 return 1;
//	  }
//	  memset(rx_buffer,0,sizeof(rx_buffer));
//
//	  sprintf(ATcommand,"AT+HTTPPARA=\"URL\",\"%s\"\r\n",url);
//	  HAL_UART_Transmit(&huart2,(uint8_t *)ATcommand,strlen(ATcommand),sendTime);
//	  HAL_UART_Receive (&huart2,(uint8_t *)rx_buffer, 100, receiveTime);
//	  HAL_Delay(1000);
//	  HAL_UART_Transmit(&huart1,(uint8_t *)rx_buffer, 100, sendTime);
//	  if(!strstr(rx_buffer,"OK")){
//		 memset(rx_buffer,0,sizeof(rx_buffer));
//			 return 1;
//	  }
//	  memset(rx_buffer,0,sizeof(rx_buffer));
//
//	  sprintf(ATcommand,"AT+HTTPPARA=\"CONTENT\",\"application/x-www-form-urlencoded\"\r\n");
//	  HAL_UART_Transmit(&huart2,(uint8_t *)ATcommand,strlen(ATcommand),sendTime);
//	  HAL_UART_Receive (&huart2,(uint8_t *)rx_buffer, 100, receiveTime);
//	  HAL_Delay(1000);
//	  HAL_UART_Transmit(&huart1,(uint8_t *)rx_buffer, 100, sendTime);
//	  if(!strstr(rx_buffer,"OK")){
//		 memset(rx_buffer,0,sizeof(rx_buffer));
//			 return 1;
//	  }
//	  memset(rx_buffer,0,sizeof(rx_buffer));
//
//	  sprintf(ATcommand,"AT+HTTPDATA=%u,10000\r\n",strlen(payload));
//	  HAL_UART_Transmit(&huart2,(uint8_t *)ATcommand,strlen(ATcommand),sendTime);
//	  HAL_UART_Receive (&huart2,(uint8_t *)rx_buffer, 100, receiveTime);
//	  HAL_Delay(1000);
//	  HAL_UART_Transmit(&huart1,(uint8_t *)rx_buffer, 100, sendTime);
//	  if(!strstr(rx_buffer,"DOWNLOAD")){
//		 memset(rx_buffer,0,sizeof(rx_buffer));
//			 return 1;
//	  }
//	  memset(rx_buffer,0,sizeof(rx_buffer));
//
//	  sprintf(ATcommand,"%s",payload);
//	  HAL_UART_Transmit(&huart2,(uint8_t *)ATcommand,strlen(ATcommand),sendTime);
//	  HAL_UART_Receive (&huart2,(uint8_t *)rx_buffer, 100, receiveTime);
////	  HAL_Delay(1000);
////	  HAL_UART_Transmit(&huart1,(uint8_t *)rx_buffer, 100, sendTime);
//	  if(!strstr(rx_buffer,"OK")){
//		 memset(rx_buffer,0,sizeof(rx_buffer));
//			 return 1;
//	  }
//	  memset(rx_buffer,0,sizeof(rx_buffer));
//
//	  sprintf(ATcommand,"AT+HTTPACTION=1\r\n");
//	  HAL_UART_Transmit(&huart2,(uint8_t *)ATcommand,strlen(ATcommand),sendTime);
//	  HAL_UART_Receive (&huart2,(uint8_t *)rx_buffer, 100, timeout);
////	  HAL_Delay(1000);
////	  HAL_UART_Transmit(&huart1,(uint8_t *)rx_buffer, 100, sendTime);
//	  if(!strstr(rx_buffer,"1,200")){
//		 memset(rx_buffer,0,sizeof(rx_buffer));
//			 return 1;
//	  }
//	  memset(rx_buffer,0,sizeof(rx_buffer));
//
//	  sprintf(ATcommand,"AT+HTTPREAD\r\n");
//	  HAL_UART_Transmit(&huart2,(uint8_t *)ATcommand,strlen(ATcommand),sendTime);
//	  HAL_UART_Receive (&huart2,(uint8_t *)rx_buffer, 100, receiveTime);
////	  HAL_Delay(1000);
////	  HAL_UART_Transmit(&huart1,(uint8_t *)rx_buffer, 100, sendTime);
//
//	  sprintf(ATcommand,"AT+HTTPTERM\r\n");
//	  HAL_UART_Transmit(&huart2,(uint8_t *)ATcommand,strlen(ATcommand),sendTime);
//	  HAL_UART_Receive (&huart2,(uint8_t *)rx_buffer, 100, receiveTime);
////	  HAL_Delay(1000);
////	  HAL_UART_Transmit(&huart1,(uint8_t *)rx_buffer, 100, sendTime);
//	  if(!strstr(rx_buffer,"OK")){
//		 memset(rx_buffer,0,sizeof(rx_buffer));
//			 return 1;
//	  }
//	  memset(rx_buffer,0,sizeof(rx_buffer));
//	  return 0;
//}
//////////////
//int configGPRS(char* apn,int timeout){
//	  int sendTime=100;
//	  int receiveTime=200;
//	  int delay=100;
//	  sprintf(ATcommand,"AT+CIPSHUT\r\n");
//	  HAL_UART_Transmit(&huart2,(uint8_t *)ATcommand,strlen(ATcommand),sendTime);
//	  HAL_UART_Receive (&huart2,(uint8_t *)rx_buffer, 100, receiveTime);
//	  HAL_Delay(delay);
//	  HAL_UART_Transmit(&huart1,(uint8_t *)rx_buffer, 100, sendTime);
//      if(!strstr(rx_buffer,"OK")){
//    	 memset(rx_buffer,0,sizeof(rx_buffer));
//	     return 1;
//	  }
//	  memset(rx_buffer,0,sizeof(rx_buffer));
//
//	  sprintf(ATcommand,"AT+SAPBR=0,1\r\n");
//	  HAL_UART_Transmit(&huart2,(uint8_t *)ATcommand,strlen(ATcommand),sendTime);
//	  HAL_UART_Receive (&huart2,(uint8_t *)rx_buffer, 100, timeout);
//	  HAL_Delay(1000);
//	  HAL_UART_Transmit(&huart1,(uint8_t *)rx_buffer, 100, sendTime);
////      if(!strstr(rx_buffer,"OK")){
////    	 memset(rx_buffer,0,sizeof(rx_buffer));
////	     return 1;
////	  }
////	  memset(rx_buffer,0,sizeof(rx_buffer));
//
//	  sprintf(ATcommand,"AT+SAPBR=3,1,\"Contype\",\"GPRS\"\r\n");
//	  HAL_UART_Transmit(&huart2,(uint8_t *)ATcommand,strlen(ATcommand),sendTime);
//	  HAL_UART_Receive (&huart2,(uint8_t *)rx_buffer, 100, receiveTime);
//	  HAL_Delay(delay);
//	  HAL_UART_Transmit(&huart1,(uint8_t *)rx_buffer, 100, sendTime);
//      if(!strstr(rx_buffer,"OK")){
//    	 memset(rx_buffer,0,sizeof(rx_buffer));
//	     return 1;
//	  }
//	  memset(rx_buffer,0,sizeof(rx_buffer));
//
//	  sprintf(ATcommand,"AT+SAPBR=3,1,\"APN\",\"%s\"\r\n",apn);
//	  HAL_UART_Transmit(&huart2,(uint8_t *)ATcommand,strlen(ATcommand),sendTime);
//	  HAL_UART_Receive (&huart2,(uint8_t *)rx_buffer, 100, receiveTime);
//	  HAL_Delay(delay);
//	  HAL_UART_Transmit(&huart1,(uint8_t *)rx_buffer, 100, sendTime);
//      if(!strstr(rx_buffer,"OK")){
//    	 memset(rx_buffer,0,sizeof(rx_buffer));
//	     return 1;
//	  }
//	  memset(rx_buffer,0,sizeof(rx_buffer));
//
//	  sprintf(ATcommand,"AT+SAPBR=1,1\r\n");
//	  HAL_UART_Transmit(&huart2,(uint8_t *)ATcommand,strlen(ATcommand),sendTime);
//	  HAL_UART_Receive (&huart2,(uint8_t *)rx_buffer, 18, 10000);
//	  HAL_Delay(delay);
//	  HAL_UART_Transmit(&huart1,(uint8_t *)rx_buffer, 100, sendTime);
//      if(!strstr(rx_buffer,"OK")){
//    	 memset(rx_buffer,0,sizeof(rx_buffer));
//	     return 1;
//	  }
//	  memset(rx_buffer,0,sizeof(rx_buffer));
//	  return 0;
//}
//int httpGet(char* url,int timeout){
//	  int sendTime=300;
//	  int receiveTime=300;
//	  int delay=100;
////	  int state=0;
////	  sprintf(ATcommand,"AT+HTTPTERM\r\n");
////	  HAL_UART_Transmit(&huart2,(uint8_t *)ATcommand,strlen(ATcommand),sendTime);
////	  HAL_UART_Receive (&huart2,(uint8_t *)rx_buffer, 100, receiveTime);
////	  HAL_Delay(delay);
////	  HAL_UART_Transmit(&huart1,(uint8_t *)rx_buffer, 100, sendTime);
//
//	  sprintf(ATcommand,"AT+HTTPINIT\r\n");
//	  HAL_UART_Transmit(&huart2,(uint8_t *)ATcommand,strlen(ATcommand),sendTime);
//	  HAL_UART_Receive (&huart2,(uint8_t *)rx_buffer, 100, receiveTime);
//	  HAL_Delay(delay);
//	  HAL_UART_Transmit(&huart1,(uint8_t *)rx_buffer, 100, sendTime);
//	  if(!strstr(rx_buffer,"OK")){
//		 memset(rx_buffer,0,sizeof(rx_buffer));
//		 return 1;
//	  }
//	  memset(rx_buffer,0,sizeof(rx_buffer));
//
//	  sprintf(ATcommand,"AT+HTTPPARA=\"CID\",1\r\n");
//	  HAL_UART_Transmit(&huart2,(uint8_t *)ATcommand,strlen(ATcommand),sendTime);
//	  HAL_UART_Receive (&huart2,(uint8_t *)rx_buffer, 100, receiveTime);
//	  HAL_Delay(delay);
//	  HAL_UART_Transmit(&huart1,(uint8_t *)rx_buffer, 100, sendTime);
//	  if(!strstr(rx_buffer,"OK")){
//		 memset(rx_buffer,0,sizeof(rx_buffer));
//		 return 1;
//	  }
//	  memset(rx_buffer,0,sizeof(rx_buffer));
//
//	  sprintf(ATcommand,"AT+HTTPPARA=\"URL\",\"%s\"\r\n",url);
//	  HAL_UART_Transmit(&huart2,(uint8_t *)ATcommand,strlen(ATcommand),sendTime);
//	  HAL_UART_Receive (&huart2,(uint8_t *)rx_buffer, 100, receiveTime);
//	  HAL_Delay(delay);
//	  HAL_UART_Transmit(&huart1,(uint8_t *)rx_buffer, 100, sendTime);
//	  if(!strstr(rx_buffer,"OK")){
//		 memset(rx_buffer,0,sizeof(rx_buffer));
//		 return 1;
//	  }
//	  memset(rx_buffer,0,sizeof(rx_buffer));
//
//	  sprintf(ATcommand,"AT+HTTPACTION=0\r\n");
//	  HAL_UART_Transmit(&huart2,(uint8_t *)ATcommand,strlen(ATcommand),sendTime);
//	  HAL_UART_Receive (&huart2,(uint8_t *)rx_buffer, 46, 30000);
//	  HAL_Delay(500);
//	  HAL_UART_Transmit(&huart1,(uint8_t *)rx_buffer, 100, sendTime);
//	  if(!strstr(rx_buffer,"0,200")){
//		 memset(rx_buffer,0,sizeof(rx_buffer));
//		 return 1;
//	  }
//	  memset(rx_buffer,0,sizeof(rx_buffer));
//
//	  sprintf(ATcommand,"AT+HTTPREAD\r\n");
//	  HAL_UART_Transmit(&huart2,(uint8_t *)ATcommand,strlen(ATcommand),sendTime);
//	  HAL_UART_Receive (&huart2,(uint8_t *)get_buffer, 72, 30000);
//	  HAL_Delay(500);
//	  HAL_UART_Transmit(&huart1,(uint8_t *)get_buffer, 100, sendTime);
//
//	  sprintf(ATcommand,"AT+HTTPTERM\r\n");
//	  HAL_UART_Transmit(&huart2,(uint8_t *)ATcommand,strlen(ATcommand),sendTime);
//	  HAL_UART_Receive (&huart2,(uint8_t *)rx_buffer, 100, receiveTime);
//	  HAL_Delay(delay);
//	  HAL_UART_Transmit(&huart1,(uint8_t *)rx_buffer, 100, sendTime);
//	  if(!strstr(rx_buffer,"OK")){
//		 memset(rx_buffer,0,sizeof(rx_buffer));
//		 return 1;
//	  }
//	  memset(rx_buffer,0,sizeof(rx_buffer));
//	  return 0;
//}
//int initHttp(char* url ){
//	  int sendTime=300;
//	  int receiveTime=300;
//	  int delay=100;
////	  int state=0;
////	  sprintf(ATcommand,"AT+HTTPTERM\r\n");
////	  HAL_UART_Transmit(&huart2,(uint8_t *)ATcommand,strlen(ATcommand),sendTime);
////	  HAL_UART_Receive (&huart2,(uint8_t *)rx_buffer, 100, receiveTime);
//
//	  sprintf(ATcommand,"AT+HTTPINIT\r\n");
//	  HAL_UART_Transmit(&huart2,(uint8_t *)ATcommand,strlen(ATcommand),sendTime);
//	  HAL_UART_Receive (&huart2,(uint8_t *)rx_buffer, 100, receiveTime);
//	  HAL_Delay(delay);
//	  HAL_UART_Transmit(&huart1,(uint8_t *)rx_buffer, 100, sendTime);
//	  if(!strstr(rx_buffer,"OK")){
//		 memset(rx_buffer,0,sizeof(rx_buffer));
//		 return 1;
//	  }
//	  memset(rx_buffer,0,sizeof(rx_buffer));
//
//	  sprintf(ATcommand,"AT+HTTPPARA=\"CID\",1\r\n");
//	  HAL_UART_Transmit(&huart2,(uint8_t *)ATcommand,strlen(ATcommand),sendTime);
//	  HAL_UART_Receive (&huart2,(uint8_t *)rx_buffer, 100, receiveTime);
//	  HAL_Delay(delay);
//	  HAL_UART_Transmit(&huart1,(uint8_t *)rx_buffer, 100, sendTime);
//	  if(!strstr(rx_buffer,"OK")){
//		 memset(rx_buffer,0,sizeof(rx_buffer));
//		 return 1;
//	  }
//	  memset(rx_buffer,0,sizeof(rx_buffer));
//
//	  sprintf(ATcommand,"AT+HTTPPARA=\"URL\",\"%s\"\r\n",url);
//	  HAL_UART_Transmit(&huart2,(uint8_t *)ATcommand,strlen(ATcommand),sendTime);
//	  HAL_UART_Receive (&huart2,(uint8_t *)rx_buffer, 100, receiveTime);
//	  HAL_Delay(delay);
//	  HAL_UART_Transmit(&huart1,(uint8_t *)rx_buffer, 100, sendTime);
//	  if(!strstr(rx_buffer,"OK")){
//		 memset(rx_buffer,0,sizeof(rx_buffer));
//		 return 1;
//	  }
//	  memset(rx_buffer,0,sizeof(rx_buffer));
//
//	  sprintf(ATcommand,"AT+HTTPPARA=\"CONTENT\",\"application/x-www-form-urlencoded\"\r\n");
//	  HAL_UART_Transmit(&huart2,(uint8_t *)ATcommand,strlen(ATcommand),sendTime);
//	  HAL_UART_Receive (&huart2,(uint8_t *)rx_buffer, 100, receiveTime);
//	  HAL_Delay(delay);
//	  HAL_UART_Transmit(&huart1,(uint8_t *)rx_buffer, 100, sendTime);
//	  if(!strstr(rx_buffer,"OK")){
//		 memset(rx_buffer,0,sizeof(rx_buffer));
//		 return 1;
//	  }
//	  memset(rx_buffer,0,sizeof(rx_buffer));
//	  return 0;
//}
//int postPayload(char* payload, int timeout){
//	  int sendTime=300;
//	  int receiveTime=300;
//	  int delay=100;
////	  int state=0;
//	  sprintf(ATcommand,"AT+HTTPDATA=%u,10000\r\n",strlen(payload));
//	  HAL_UART_Transmit(&huart2,(uint8_t *)ATcommand,strlen(ATcommand),sendTime);
//	  HAL_UART_Receive (&huart2,(uint8_t *)rx_buffer, 100, receiveTime);
//	  HAL_Delay(delay);
//	  HAL_UART_Transmit(&huart1,(uint8_t *)rx_buffer, 100, sendTime);
//	  if(!strstr(rx_buffer,"DOWNLOAD")){
//		 memset(rx_buffer,0,sizeof(rx_buffer));
//		 return 1;
//	  }
//	  memset(rx_buffer,0,sizeof(rx_buffer));
//
//	  sprintf(ATcommand,"%s",payload);
//	  HAL_UART_Transmit(&huart2,(uint8_t *)ATcommand,strlen(ATcommand),sendTime);
//	  HAL_UART_Receive (&huart2,(uint8_t *)rx_buffer, 500, receiveTime);
//	  HAL_Delay(delay);
//	  HAL_UART_Transmit(&huart1,(uint8_t *)rx_buffer, 500, sendTime);
//	  if(!strstr(rx_buffer,"OK")){
//		 memset(rx_buffer,0,sizeof(rx_buffer));
//		 return 1;
//	  }
//	  memset(rx_buffer,0,sizeof(rx_buffer));
//
//	  sprintf(ATcommand,"AT+HTTPACTION=1\r\n");
//	  HAL_UART_Transmit(&huart2,(uint8_t *)ATcommand,strlen(ATcommand),sendTime);
//	  HAL_UART_Receive (&huart2,(uint8_t *)rx_buffer, 46, 30000);
//	  HAL_Delay(delay+200);
//	  HAL_UART_Transmit(&huart1,(uint8_t *)rx_buffer, 100, sendTime);
//	  if(!strstr(rx_buffer,"1,200")){
//		 memset(rx_buffer,0,sizeof(rx_buffer));
//		 return 1;
//	  }
//	  memset(rx_buffer,0,sizeof(rx_buffer));
//
//	  sprintf(ATcommand,"AT+HTTPREAD\r\n");
//	  HAL_UART_Transmit(&huart2,(uint8_t *)ATcommand,strlen(ATcommand),sendTime);
//	  HAL_UART_Receive (&huart2,(uint8_t *)rx_buffer, 36, 30000);
//	  HAL_Delay(delay+200);
//	  HAL_UART_Transmit(&huart1,(uint8_t *)rx_buffer, 100, sendTime);
//	  return 0;
//}
//int termHttp(){
//	  int sendTime=300;
//	  int receiveTime=300;
//	  int delay=100;
//
//	  sprintf(ATcommand,"AT+HTTPTERM\r\n");
//	  HAL_UART_Transmit(&huart2,(uint8_t *)ATcommand,strlen(ATcommand),sendTime);
//	  HAL_UART_Receive (&huart2,(uint8_t *)rx_buffer, 100, receiveTime);
//	  HAL_Delay(delay);
//	  HAL_UART_Transmit(&huart1,(uint8_t *)rx_buffer, 100, sendTime);
//	  if(!strstr(rx_buffer,"OK")){
//		 memset(rx_buffer,0,sizeof(rx_buffer));
//			 return 1;
//	  }
//	  memset(rx_buffer,0,sizeof(rx_buffer));
//	  return 0;
//}
/////////////

//int configGPRS(char* apn,int timeout){
//	  int sendTime=100;
//	  int receiveTime=200;
//	  int delay=100;
//	  sprintf(ATcommand,"AT+CIPSHUT\r\n");
//	  HAL_UART_Transmit(&huart2,(uint8_t *)ATcommand,strlen(ATcommand),sendTime);
//	  HAL_UART_Receive (&huart2,(uint8_t *)rx_buffer, 100, receiveTime);
//	  HAL_Delay(delay);
////	  HAL_UART_Transmit(&huart1,(uint8_t *)rx_buffer, 100, sendTime);
//      if(!strstr(rx_buffer,"OK")){
//    	 memset(rx_buffer,0,sizeof(rx_buffer));
//	     return 1;
//	  }
//	  memset(rx_buffer,0,sizeof(rx_buffer));
//
//	  sprintf(ATcommand,"AT+SAPBR=0,1\r\n");
//	  HAL_UART_Transmit(&huart2,(uint8_t *)ATcommand,strlen(ATcommand),sendTime);
//	  HAL_UART_Receive (&huart2,(uint8_t *)rx_buffer, 100, timeout); ////****
//	  HAL_Delay(delay);
////	  HAL_UART_Transmit(&huart1,(uint8_t *)rx_buffer, 100, sendTime);
////      if(!strstr(rx_buffer,"OK")){
////    	 memset(rx_buffer,0,sizeof(rx_buffer));
////	     return 1;
////	  }
//	  memset(rx_buffer,0,sizeof(rx_buffer));
//
//	  sprintf(ATcommand,"AT+SAPBR=3,1,\"Contype\",\"GPRS\"\r\n");
//	  HAL_UART_Transmit(&huart2,(uint8_t *)ATcommand,strlen(ATcommand),sendTime);
//	  HAL_UART_Receive (&huart2,(uint8_t *)rx_buffer, 100, receiveTime);
//	  HAL_Delay(delay);
////	  HAL_UART_Transmit(&huart1,(uint8_t *)rx_buffer, 100, sendTime);
//      if(!strstr(rx_buffer,"OK")){
//    	 memset(rx_buffer,0,sizeof(rx_buffer));
//	     return 1;
//	  }
//	  memset(rx_buffer,0,sizeof(rx_buffer));
//
//	  sprintf(ATcommand,"AT+SAPBR=3,1,\"APN\",\"%s\"\r\n",apn);
//	  HAL_UART_Transmit(&huart2,(uint8_t *)ATcommand,strlen(ATcommand),sendTime);
//	  HAL_UART_Receive (&huart2,(uint8_t *)rx_buffer,100, receiveTime);
//	  HAL_Delay(delay);
////	  HAL_UART_Transmit(&huart1,(uint8_t *)rx_buffer, 100, sendTime);
//
//      if(!strstr(rx_buffer,"OK")){
//    	 memset(rx_buffer,0,sizeof(rx_buffer));
//	     return 1;
//	  }
//	  memset(rx_buffer,0,sizeof(rx_buffer));
//
////	  sprintf(ATcommand,"AT+SAPBR=1,1\r\n");
////	  HAL_UART_Transmit(&huart2,(uint8_t *)ATcommand,strlen(ATcommand),sendTime);
////	  HAL_UART_Receive (&huart2,(uint8_t *)rx_buffer, 100, timeout); // OK\r has length of four
//////	  HAL_Delay(1000);
//////	  HAL_UART_Transmit(&huart1,(uint8_t *)rx_buffer, 100, sendTime);
////      if(!strstr(rx_buffer,"OK")){
////    	 memset(rx_buffer,0,sizeof(rx_buffer));
////	     return 1;
////	  }
////	  memset(rx_buffer,0,sizeof(rx_buffer));
//	  return 0;
//}
//int httpGet(char* url,int timeout){
//	  int sendTime=100;
//	  int receiveTime=200;
//	  int delay=100;
////	  sprintf(ATcommand,"AT+HTTPTERM\r\n");
////	  HAL_UART_Transmit(&huart2,(uint8_t *)ATcommand,strlen(ATcommand),sendTime);
////	  HAL_UART_Receive (&huart2,(uint8_t *)rx_buffer, 100, receiveTime);
//
////	  sprintf(ATcommand,"AT+SAPBR=1,1\r\n");
////	  HAL_UART_Transmit(&huart2,(uint8_t *)ATcommand,strlen(ATcommand),sendTime);
////	  HAL_UART_Receive (&huart2,(uint8_t *)rx_buffer, 100, 8000); //// ***** //////
////	  HAL_Delay(delay);
////	  HAL_UART_Transmit(&huart1,(uint8_t *)rx_buffer, 100, sendTime);
////      if(!strstr(rx_buffer,"OK")){
////    	 memset(rx_buffer,0,sizeof(rx_buffer));
////	     return 1;
////	  }
////	  memset(rx_buffer,0,sizeof(rx_buffer));
//
//	  sprintf(ATcommand,"AT+HTTPINIT\r\n");
//	  HAL_UART_Transmit(&huart2,(uint8_t *)ATcommand,strlen(ATcommand),sendTime);
//	  HAL_UART_Receive (&huart2,(uint8_t *)rx_buffer, 100, receiveTime);
//	  HAL_Delay(delay);
//	  HAL_UART_Transmit(&huart1,(uint8_t *)rx_buffer, 100, sendTime);
//	  if(!strstr(rx_buffer,"OK")){
//		 memset(rx_buffer,0,sizeof(rx_buffer));
//			 return 1;
//	  }
//	  memset(rx_buffer,0,sizeof(rx_buffer));
//
//	  sprintf(ATcommand,"AT+HTTPPARA=\"CID\",1\r\n");
//	  HAL_UART_Transmit(&huart2,(uint8_t *)ATcommand,strlen(ATcommand),sendTime);
//	  HAL_UART_Receive (&huart2,(uint8_t *)rx_buffer, 100, receiveTime);
//	  HAL_Delay(delay);
//	  HAL_UART_Transmit(&huart1,(uint8_t *)rx_buffer, 100, sendTime);
//	  if(!strstr(rx_buffer,"OK")){
//		 memset(rx_buffer,0,sizeof(rx_buffer));
//			 return 1;
//	  }
//	  memset(rx_buffer,0,sizeof(rx_buffer));
//
//	  sprintf(ATcommand,"AT+HTTPPARA=\"URL\",\"%s\"\r\n",url);
//	  HAL_UART_Transmit(&huart2,(uint8_t *)ATcommand,strlen(ATcommand),sendTime);
//	  HAL_UART_Receive (&huart2,(uint8_t *)rx_buffer, 100, receiveTime);
//	  HAL_Delay(delay);
//	  HAL_UART_Transmit(&huart1,(uint8_t *)rx_buffer, 100, sendTime);
//	  if(!strstr(rx_buffer,"OK")){
//		 memset(rx_buffer,0,sizeof(rx_buffer));
//			 return 1;
//	  }
//	  memset(rx_buffer,0,sizeof(rx_buffer));
//
//	  sprintf(ATcommand,"AT+HTTPACTION=0\r\n");
//	  HAL_UART_Transmit(&huart2,(uint8_t *)ATcommand,strlen(ATcommand),sendTime);
//	  HAL_UART_Receive (&huart2,(uint8_t *)rx_buffer, 46, timeout); //// *****
//	  HAL_Delay(delay);
//	  HAL_UART_Transmit(&huart1,(uint8_t *)rx_buffer, 100, sendTime);
//	  if(!strstr(rx_buffer,"0,200")){
//		 memset(rx_buffer,0,sizeof(rx_buffer));
//			 return 1;
//	  }
//	  memset(rx_buffer,0,sizeof(rx_buffer));
//
//	  sprintf(ATcommand,"AT+HTTPREAD\r\n");
//	  HAL_UART_Transmit(&huart2,(uint8_t *)ATcommand,strlen(ATcommand),sendTime);
//	  HAL_UART_Receive (&huart2,(uint8_t *)get_buffer, 72, timeout);
//	  HAL_Delay(delay);
//	  HAL_UART_Transmit(&huart1,(uint8_t *)get_buffer, 100, sendTime);
//
//	  sprintf(ATcommand,"AT+HTTPTERM\r\n");
//	  HAL_UART_Transmit(&huart2,(uint8_t *)ATcommand,strlen(ATcommand),sendTime);
//	  HAL_UART_Receive (&huart2,(uint8_t *)rx_buffer, 100, receiveTime);
//	  HAL_Delay(delay);
//	  HAL_UART_Transmit(&huart1,(uint8_t *)rx_buffer, 100, sendTime);
//	  if(!strstr(rx_buffer,"OK")){
//		 memset(rx_buffer,0,sizeof(rx_buffer));
//			 return 1;
//	  }
//	  memset(rx_buffer,0,sizeof(rx_buffer));
//
//	  sprintf(ATcommand,"AT+SAPBR=0,1\r\n");
//	  HAL_UART_Transmit(&huart2,(uint8_t *)ATcommand,strlen(ATcommand),sendTime);
//	  HAL_UART_Receive (&huart2,(uint8_t *)rx_buffer, 18, 10000); //// *****
//	  HAL_Delay(delay);
//	  HAL_UART_Transmit(&huart1,(uint8_t *)rx_buffer, 100, sendTime);
//      if(!strstr(rx_buffer,"OK")){
//    	 memset(rx_buffer,0,sizeof(rx_buffer));
//	     return 1;
//	  }
//	  memset(rx_buffer,0,sizeof(rx_buffer));
//	  sprintf(ATcommand,"AT+CIPSHUT\r\n");
//	  HAL_UART_Transmit(&huart2,(uint8_t *)ATcommand,strlen(ATcommand),sendTime);
//	  HAL_UART_Receive (&huart2,(uint8_t *)rx_buffer, 100, receiveTime);
//	  HAL_Delay(delay);
//	  HAL_UART_Transmit(&huart1,(uint8_t *)rx_buffer, 100, sendTime);
//      if(!strstr(rx_buffer,"OK")){
//    	 memset(rx_buffer,0,sizeof(rx_buffer));
//	     return 1;
//	  }
//	  memset(rx_buffer,0,sizeof(rx_buffer));
//	  return 0;
//}
//int initHttp(char* url){
//	  int sendTime=100;
//	  int receiveTime=200;
//	  int delay=100;
//	  int timeout=8000;
////	  sprintf(ATcommand,"AT+HTTPTERM\r\n");
////	  HAL_UART_Transmit(&huart2,(uint8_t *)ATcommand,strlen(ATcommand),sendTime);
////	  HAL_UART_Receive (&huart2,(uint8_t *)rx_buffer, 100, receiveTime);
//
//
//	  sprintf(ATcommand,"AT+SAPBR=1,1\r\n");
//	  HAL_UART_Transmit(&huart2,(uint8_t *)ATcommand,strlen(ATcommand),sendTime);
//	  HAL_UART_Receive (&huart2,(uint8_t *)rx_buffer, 100, timeout);////****
//	  HAL_Delay(delay);
//	  HAL_UART_Transmit(&huart1,(uint8_t *)rx_buffer, 100, sendTime);
//      if(!strstr(rx_buffer,"OK")){
//    	 memset(rx_buffer,0,sizeof(rx_buffer));
//	     return 1;
//	  }
//	  memset(rx_buffer,0,sizeof(rx_buffer));
//
//
//	  sprintf(ATcommand,"AT+HTTPINIT\r\n");
//	  HAL_UART_Transmit(&huart2,(uint8_t *)ATcommand,strlen(ATcommand),sendTime);
//	  HAL_UART_Receive (&huart2,(uint8_t *)rx_buffer, 100, receiveTime);
//	  HAL_Delay(delay);
//	  HAL_UART_Transmit(&huart1,(uint8_t *)rx_buffer, 100, sendTime);
//	  if(!strstr(rx_buffer,"OK")){
//		 memset(rx_buffer,0,sizeof(rx_buffer));
//			 return 1;
//	  }
//	  memset(rx_buffer,0,sizeof(rx_buffer));
//
//	  sprintf(ATcommand,"AT+HTTPPARA=\"CID\",1\r\n");
//	  HAL_UART_Transmit(&huart2,(uint8_t *)ATcommand,strlen(ATcommand),sendTime);
//	  HAL_UART_Receive (&huart2,(uint8_t *)rx_buffer, 100, receiveTime);
//	  HAL_Delay(delay);
//	  HAL_UART_Transmit(&huart1,(uint8_t *)rx_buffer, 100, sendTime);
//	  if(!strstr(rx_buffer,"OK")){
//		 memset(rx_buffer,0,sizeof(rx_buffer));
//			 return 1;
//	  }
//	  memset(rx_buffer,0,sizeof(rx_buffer));
//
//	  sprintf(ATcommand,"AT+HTTPPARA=\"URL\",\"%s\"\r\n",url);
//	  HAL_UART_Transmit(&huart2,(uint8_t *)ATcommand,strlen(ATcommand),sendTime);
//	  HAL_UART_Receive (&huart2,(uint8_t *)rx_buffer, 100, receiveTime);
//	  HAL_Delay(delay);
//	  HAL_UART_Transmit(&huart1,(uint8_t *)rx_buffer, 100, sendTime);
//	  if(!strstr(rx_buffer,"OK")){
//		 memset(rx_buffer,0,sizeof(rx_buffer));
//			 return 1;
//	  }
//	  memset(rx_buffer,0,sizeof(rx_buffer));
//
//	  sprintf(ATcommand,"AT+HTTPPARA=\"CONTENT\",\"application/x-www-form-urlencoded\"\r\n");
//	  HAL_UART_Transmit(&huart2,(uint8_t *)ATcommand,strlen(ATcommand),sendTime);
//	  HAL_UART_Receive (&huart2,(uint8_t *)rx_buffer, 100, receiveTime);
//	  HAL_Delay(delay);
//	  HAL_UART_Transmit(&huart1,(uint8_t *)rx_buffer, 100, sendTime);
//	  if(!strstr(rx_buffer,"OK")){
//		 memset(rx_buffer,0,sizeof(rx_buffer));
//			 return 1;
//	  }
//	  memset(rx_buffer,0,sizeof(rx_buffer));
//	  return 0;
//}
//int postPayload(char* payload, int timeout){
//	  int sendTime=100;
//	  int receiveTime=200;
//	  int delay=100;
//
//	  sprintf(ATcommand,"AT+HTTPDATA=%u,10000\r\n",strlen(payload));
//	  HAL_UART_Transmit(&huart2,(uint8_t *)ATcommand,strlen(ATcommand),sendTime);
//	  HAL_UART_Receive (&huart2,(uint8_t *)rx_buffer, 100, receiveTime);
//	  HAL_Delay(delay);
//	  HAL_UART_Transmit(&huart1,(uint8_t *)rx_buffer, 100, sendTime);
//	  if(!strstr(rx_buffer,"DOWNLOAD")){
//		 memset(rx_buffer,0,sizeof(rx_buffer));
//			 return 1;
//	  }
//	  memset(rx_buffer,0,sizeof(rx_buffer));
//
//	  sprintf(ATcommand,"%s",payload);
//	  HAL_UART_Transmit(&huart2,(uint8_t *)ATcommand,strlen(ATcommand),sendTime);
//	  HAL_UART_Receive (&huart2,(uint8_t *)rx_buffer, 100, receiveTime);
//	  HAL_Delay(delay);
//	  HAL_UART_Transmit(&huart1,(uint8_t *)rx_buffer, 100, sendTime);
//	  if(!strstr(rx_buffer,"OK")){
//		 memset(rx_buffer,0,sizeof(rx_buffer));
//			 return 1;
//	  }
//	  memset(rx_buffer,0,sizeof(rx_buffer));
//
//	  sprintf(ATcommand,"AT+HTTPACTION=1\r\n");
//	  HAL_UART_Transmit(&huart2,(uint8_t *)ATcommand,strlen(ATcommand),sendTime);
//	  HAL_UART_Receive (&huart2,(uint8_t *)rx_buffer, 46, timeout);////****
//	  HAL_Delay(delay);
//	  HAL_UART_Transmit(&huart1,(uint8_t *)rx_buffer, 100, sendTime);
//	  if(!strstr(rx_buffer,"1,200")){
//		 memset(rx_buffer,0,sizeof(rx_buffer));
//			 return 1;
//	  }
//	  memset(rx_buffer,0,sizeof(rx_buffer));
//
//	  sprintf(ATcommand,"AT+HTTPREAD\r\n");
//	  HAL_UART_Transmit(&huart2,(uint8_t *)ATcommand,strlen(ATcommand),sendTime);
//	  HAL_UART_Receive (&huart2,(uint8_t *)rx_buffer, 36, timeout);
//	  HAL_Delay(delay);
//	  HAL_UART_Transmit(&huart1,(uint8_t *)rx_buffer, 100, sendTime);
//	  return 0;
//}
//int termHttp(){
//	  int sendTime=100;
//	  int receiveTime=200;
//	  int delay=100;
//	  int timeout=10000;
//
//	  sprintf(ATcommand,"AT+HTTPTERM\r\n");
//	  HAL_UART_Transmit(&huart2,(uint8_t *)ATcommand,strlen(ATcommand),sendTime);
//	  HAL_UART_Receive (&huart2,(uint8_t *)rx_buffer, 100, receiveTime);
//	  HAL_Delay(delay);
//	  HAL_UART_Transmit(&huart1,(uint8_t *)rx_buffer, 100, sendTime);
//	  if(!strstr(rx_buffer,"OK")){
//		 memset(rx_buffer,0,sizeof(rx_buffer));
//			 return 1;
//	  }
//	  memset(rx_buffer,0,sizeof(rx_buffer));
//
////	  sprintf(ATcommand,"AT+SAPBR=0,1\r\n");
////	  HAL_UART_Transmit(&huart2,(uint8_t *)ATcommand,strlen(ATcommand),sendTime);
////	  HAL_UART_Receive (&huart2,(uint8_t *)rx_buffer, 18, timeout);////****
////	  HAL_Delay(delay);
////	  HAL_UART_Transmit(&huart1,(uint8_t *)rx_buffer, 100, sendTime);
////      if(!strstr(rx_buffer,"OK")){
////    	 memset(rx_buffer,0,sizeof(rx_buffer));
////	     return 1;
////	  }
////	  memset(rx_buffer,0,sizeof(rx_buffer));
////	  sprintf(ATcommand,"AT+CIPSHUT\r\n");
////	  HAL_UART_Transmit(&huart2,(uint8_t *)ATcommand,strlen(ATcommand),sendTime);
////	  HAL_UART_Receive (&huart2,(uint8_t *)rx_buffer, 100, receiveTime);
////	  HAL_Delay(delay);
////	  HAL_UART_Transmit(&huart1,(uint8_t *)rx_buffer, 100, sendTime);
////      if(!strstr(rx_buffer,"OK")){
////    	 memset(rx_buffer,0,sizeof(rx_buffer));
////	     return 1;
////	  }
////	  memset(rx_buffer,0,sizeof(rx_buffer));
//	  return 0;
//}

void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
	if(huart->Instance == USART3){
		  rxCplt=1;
		  if(rate>sleepthre){
			  sleepCplt=1;
		  }
		  else{
				if(sampleNumber%rate==0){
					if(getLocation()!=2){
						nSrc++;
					}
			       	if(nSrc==BLOCKSIZE)
			       	{
			       		nSrc=BLOCKSIZE-1;
			       	}
			       	sampleNumber=0;
				}
				sampleNumber++;
		  }
	}
	if (huart == &huart2)
	{
			get_answer();
	}
}
int getLocation(){
		Msgindex=0;
		strcpy(Txdata,(char*)(Rxdata));
//		HAL_UART_Transmit(&huart1, (uint8_t*)Txdata, strlen(Txdata), 1000);
		ptr=strstr(Txdata,"GPRMC");
		if(*ptr=='G')
		{
			while(1)
			{
				GPS_Payyload[Msgindex]=*ptr;
				Msgindex++;
				*ptr=*(ptr+Msgindex);
				if(*ptr=='\n')
				{
					GPS_Payyload[Msgindex]='\0';
					break;
				}
			}
			sscanf(GPS_Payyload,"GPRMC,%f,%c,%f,N,%f,",&time,&check,&Latitude,&Longitude);

			if(check == 'A')
			{
				Hours=(int)time/10000;
				Min=(int)(time-(Hours*10000))/100;
				Sec=(int)(time-((Hours*10000)+(Min*100)));
				deglon= (int) Longitude/100;
				Longitude = Longitude - deglon*100;
				deglat =(int) Latitude/100;
				Latitude= Latitude - deglat*100;
				Longitude=deglon+Longitude/60;
				Latitude=deglat+Latitude/60;
				gpsDatas[nSrc].Hours=Hours;
				gpsDatas[nSrc].Min=Min;
				gpsDatas[nSrc].Sec=Sec;
				gpsDatas[nSrc].Latitude=Latitude;
				gpsDatas[nSrc].Longitude=Longitude;
				return 0;
			}else{
//				print("Invalid signals\r\n");
				gpsDatas[nSrc].Hours= INVALIDDATA;
				gpsDatas[nSrc].Min=INVALIDDATA;
				gpsDatas[nSrc].Sec=INVALIDDATA;
				gpsDatas[nSrc].Latitude=INVALIDDATA;
				gpsDatas[nSrc].Longitude=INVALIDDATA;
				return 1;
			}
		}
		return 2;
}
void makePayload(){
    int idx = (nSrc > 0) ? (nSrc - 1) : 0;
    // ساخت تایم‌استمپ: Year دو رقمی است (YY) → 2000+YY
    unsigned Year = 25;
    unsigned Month = 6;
    unsigned Day = 6;
    unsigned year4 = 2000 + Year;  // Year را در getLocation پر کن

    // battVolt همین حالا در batteryCalibration() محاسبه می‌شود (ولت)
    // و قبل از makePayload مقداردهی می‌شود. :contentReference[oaicite:7]{index=7}

    snprintf(payload, sizeof(payload),
        "deviceId=da335ca4-edeb-4f7c-8cbc-7023e6aa89f3"
        "&latitude=%.6f"
        "&longitude=%.6f"
        "&timestamp=%04u-%02u-%02uT%02u:%02u:%02uZ"
        "&accuracy="
        "&altitude="
        "&battery=%.2f"
        "&status=active",
        gpsDatas[idx].Latitude,
        gpsDatas[idx].Longitude,
        year4, Month, Day,
        gpsDatas[idx].Hours, gpsDatas[idx].Min, gpsDatas[idx].Sec,
        battVolt
    );
}
//void makePayload(){
//	sprintf(payload,"temp=");
//	  strncat(payload,IdNumber,IDLENGTH);
//	  for (int i=0;i<nSrc;++i){
//		  strcat(payload,"(");
//		  sprintf(charVal,"%f",gpsDatas[i].Longitude);
//		  strcat(payload,charVal);
//		  strcat(payload,"-");
//		  sprintf(charVal,"%f",gpsDatas[i].Latitude);
//		  strcat(payload,charVal);
//		  strcat(payload,")");
//	  }
//	  strcat(payload,"&hum=");
//	  for (int i=0;i<nSrc;++i){
//		  strcat(payload,"(");
//		  sprintf(charVal,"%u",gpsDatas[i].Hours);
//		  strcat(payload,charVal);
//		  strcat(payload,":");
//		  sprintf(charVal,"%u",gpsDatas[i].Min);
//		  strcat(payload,charVal);
//		  strcat(payload,":");
//		  sprintf(charVal,"%u",gpsDatas[i].Sec);
//		  strcat(payload,charVal);
//		  strcat(payload,")");
//	  }
//	  print(payload);
//}
void makePayloadSMS(){
	int numSMS=0;

	sprintf(smsPayload,"Device ID is");
	strncat(smsPayload,IdNumber,IDLENGTH);
	for (int i=0;i<EEpromIn;++i){
		if(i%smsDwn==0){
			EEPROM_Read(i, 0, EEtime, 3);
			EElong=EEPROM_Read_NUM(i, 3);
			EElat=EEPROM_Read_NUM(i, 7);
			sprintf(charVal,"(%f-%f)",EElong,EElat);
		    strcat(smsPayload,charVal);
		    sprintf(charVal," - %u:%u:%u",EEtime[0],EEtime[1],EEtime[2]);
		    strcat(smsPayload,charVal);
		    if(numSMS==2){
				if(GSM_send_message(smsPayload,mobileNumber)==0){
					print("SMS is OK\r\n");
				}
				sprintf(smsPayload,"Device ID is");
				strncat(smsPayload,IdNumber,IDLENGTH);
				numSMS=0;
		    }
		    numSMS++;
		}
	}
	EEpromIn=0;
	EEPROM_Write_NUM (INFOPAGE,IDLENGTH+APNLENGTH+4,EEpromIn);
}
void makeEEPayload(){
	for(int i=0; i<nSrc0;++i){
		EEtime[0]= gpsDatasEEprom[i].Hours;
		EEtime[1]= gpsDatasEEprom[i].Min;
		EEtime[2]= gpsDatasEEprom[i].Sec;
		EEPROM_Write(EEpromIn+i, 0, EEtime,3);
		EEPROM_Write_NUM (EEpromIn+i, 3, gpsDatasEEprom[i].Longitude);
		EEPROM_Write_NUM (EEpromIn+i, 7, gpsDatasEEprom[i].Latitude);
	}
	EEpromIn=EEpromIn+nSrc0;
	print("Save in EEPROM\r\n");

	sprintf(charVal,"EEpromIn:%d",EEpromIn);
	print(charVal);
}
int getPhon(){
	  print("Enter Phone Number:\r\n");
	  HAL_UART_Receive (&huart1, (uint8_t *)rx_buffer, 100,initWait*1000 );
	  if(!strstr(rx_buffer,"\r")){
		 memset(rx_buffer,0,sizeof(rx_buffer));
		 return 1;
	  }
	  strncpy(mobileNumber,(char*)(rx_buffer), strlen(rx_buffer)-strlen("\r"));
 	  memset(rx_buffer,0,sizeof(rx_buffer));
 	  return 0;
}
int getId(){
	  print("Enter ID:\r\n");
	  HAL_UART_Receive(&huart1, (uint8_t *)rx_buffer, 100,initWait*1000);
	  if(!strstr(rx_buffer,"\r")){
		 memset(rx_buffer,0,sizeof(rx_buffer));
		 return 1;
	  }
	  strncpy(IdNumber,(char*)(rx_buffer), strlen(rx_buffer)-strlen("\r"));
	  memset(rx_buffer,0,sizeof(rx_buffer));
	  return 0;
}
int getApn(){
	  print("Enter apn (1)hamrahaval (2)irancel (3)rightel:\r\n");
	  HAL_UART_Receive(&huart1, (uint8_t *)rx_buffer, 100,initWait*1000);
	  if(!strstr(rx_buffer,"\r")){
		 memset(rx_buffer,0,sizeof(rx_buffer));
		 return 1;
	  }
	  strncpy(apnNum,(char*)(rx_buffer), strlen(rx_buffer)-strlen("\r"));
	  memset(rx_buffer,0,sizeof(rx_buffer));

	  chooseApn();
	  return 0;
}
void chooseApn(){
	  if(strstr(apnNum,"1")){
		  sprintf(apn,"mcinet");
	  }
	  else if(strstr(apnNum,"2")){
		  sprintf(apn,"mtnirancell");
	  }
	  else if(strstr(apnNum,"3")){
		  sprintf(apn,"RighTel");
	  }
}
void configNeo(){
	int sendTime=100;
	uint8_t buffer[] = {0xB5 ,0x62 ,0x06 ,0x08 ,0x06 ,0x00 ,0x88 ,0x13 ,0x01 ,0x00 ,0x01 ,0x00 ,0xB1 ,0x49};
	HAL_UART_Transmit(&huart3,buffer, sizeof(buffer), sendTime);

}
void setRate(){
	int sendTime=100;
	uint8_t msb = (rate & 0xFF00U) >> 8U;
	uint8_t lsb = (rate & 0x00FFU);
	uint8_t buffer[] = {0xB5 ,0x62 ,0x06 ,0x08 ,0x06 ,0x00 ,lsb ,msb ,0x01 ,0x00 ,0x01 ,0x00 ,0x00,0x00};
	uint8_t CK_A = 0, CK_B = 0;
	 for(int I=2;I<sizeof(buffer);I++)
	 {
	 CK_A = CK_A + buffer[I];
	 CK_B = CK_B + CK_A;
	 }
	 buffer[12]=CK_A;
	 buffer[13]=CK_A;
	HAL_UART_Transmit(&huart3,buffer, sizeof(buffer), sendTime);
}
void checkWatchDog(){
	if (__HAL_RCC_GET_FLAG(RCC_FLAG_IWDGRST) != RESET)
	{
		wdgRst=1;
		numOfWk=EEPROM_Read_NUM (INFOPAGE,IDLENGTH+APNLENGTH);
		rate=EEPROM_Read_NUM(INFOPAGE-2,0);

		if(rate>sleepthre){
			if(((int)((numOfWk+1)*wdgTimer)%(rate)!=0)){
				  ++numOfWk;

				  //save configurations EEprom
				  EEPROM_Write_NUM (INFOPAGE, IDLENGTH+APNLENGTH, numOfWk);

				  //sleep micro
				  print("Going to sleep\r\n");
				  HAL_SuspendTick();
				  HAL_PWR_EnterSTOPMode(PWR_LOWPOWERREGULATOR_ON, PWR_STOPENTRY_WFI);
			}
		}
		__HAL_RCC_CLEAR_RESET_FLAGS();
	}
}
void batteryCalibration(){
	battVolt=(float)battStage/adc_bit;
	battVolt=battVolt*adc_ref;
	battVolt=battVolt*2;
}
void checkResetFlag(){
	if (wdgRst == 1)
	{
		  EEPROM_Read(INFOPAGE-1, 0,(uint8_t *)mobileNumber, PHONENUMBERLENGTH);
		  HAL_UART_Transmit(&huart1,(uint8_t *)mobileNumber, strlen(mobileNumber), 100);
		  EEPROM_Read(INFOPAGE, 0, (uint8_t *)IdNumber, IDLENGTH);
		  HAL_UART_Transmit(&huart1,(uint8_t *)IdNumber, strlen(IdNumber), 100);
		  EEPROM_Read(INFOPAGE, IDLENGTH, (uint8_t *)apnNum, APNLENGTH);
		  chooseApn();
		  HAL_UART_Transmit(&huart1,(uint8_t *)apn, strlen(apn), 100);  	    	  // EEPROM
		  numOfWk=EEPROM_Read_NUM (INFOPAGE,IDLENGTH+APNLENGTH);
		  EEpromIn=EEPROM_Read_NUM (INFOPAGE,IDLENGTH+APNLENGTH+4);

//		  HAL_Delay(10000);

//		  EEPROM_Read(INFOPAGE, PHONENUMBERLENGTH, (uint8_t *)IdNumber, IDLENGTH);
//		  HAL_UART_Transmit(&huart1,(uint8_t *)IdNumber, strlen(IdNumber), 100);
	}else{
	    if(getPhon()==0){
	   	  HAL_UART_Transmit(&huart1,(uint8_t *)mobileNumber, strlen(mobileNumber), 100);
	   	  EEPROM_Write(INFOPAGE-1, 0, (uint8_t *)mobileNumber, PHONENUMBERLENGTH);
	    }else{
	  	  EEPROM_Read(INFOPAGE-1, 0,(uint8_t *)mobileNumber, PHONENUMBERLENGTH);
	   	  HAL_UART_Transmit(&huart1,(uint8_t *)mobileNumber, strlen(mobileNumber), 100);
	    }
	    HAL_IWDG_Refresh(&hiwdg);
	    if(getId()==0){
	   	  HAL_UART_Transmit(&huart1,(uint8_t *)IdNumber, strlen(IdNumber), 100);
	   	  EEPROM_Write(INFOPAGE, 0, (uint8_t *)IdNumber, IDLENGTH);
	    }else{
	  	  EEPROM_Read(INFOPAGE, 0, (uint8_t *)IdNumber, IDLENGTH);
	   	  HAL_UART_Transmit(&huart1,(uint8_t *)IdNumber, strlen(IdNumber), 100);
	    }
	    HAL_IWDG_Refresh(&hiwdg);
	    if(getApn()==0){
	   	  HAL_UART_Transmit(&huart1,(uint8_t *)apn, strlen(apn), 100);
	   	  EEPROM_Write(INFOPAGE, IDLENGTH, (uint8_t *)apnNum, APNLENGTH);
	    }else{
	  	  EEPROM_Read(INFOPAGE, IDLENGTH, (uint8_t *)apnNum, APNLENGTH);
	  	  chooseApn();
	   	  HAL_UART_Transmit(&huart1,(uint8_t *)apn, strlen(apn), 100);
	    }
//	    HAL_Delay(5000);
	    EEPROM_Write_NUM (INFOPAGE,IDLENGTH+APNLENGTH+4,EEpromIn);
	    EEPROM_Write_NUM (INFOPAGE,IDLENGTH+APNLENGTH,numOfWk);
	}
}
void rx_buffer_clear (void)
{
		uart1_rx_index = 0;

		memset(uart1_rx_buffer, 0, RX_BUFFER_SIZE);
}
void get_answer (void)
{
		if(uart1_rx_index > (RX_BUFFER_SIZE - 1))
		{
				uart1_rx_index = 0;
		}

		uart1_rx_buffer[uart1_rx_index++] = uart1_rx_temp;

		HAL_UART_Receive_IT(&huart2, (uint8_t *)&uart1_rx_temp, 1);
}
void send_string (char *msg)
{
    HAL_UART_Receive_IT(&huart2, (uint8_t *)&uart1_rx_temp, 1);

    HAL_UART_Transmit(&huart2, (uint8_t *)msg, strlen(msg), 1000);
}
uint8_t GSM_send_message (char *msg, char *number)
{
    char _buffer[RX_BUFFER_SIZE];
    uint16_t timeout=10000;
    sprintf(_buffer, "AT+CMGS=\"%s\"\r\n", number);

    if (send_AT_command(_buffer, "\r\n>",timeout) == 1)
    {
        rx_buffer_clear();
        return 1;
    }
		else
		{
        sprintf(_buffer, "%s%c", msg, 26);

			  if (send_AT_command(_buffer, "+CMGS",30000))
				{
			      rx_buffer_clear();
					  return 0;
		    }
		    else
		    {
			      rx_buffer_clear();
					  return 1;
		    }
    }
}
uint8_t GPRS_Init(char* apn){
	char _buffer[RX_BUFFER_SIZE];
	uint16_t timeout=10000;
	sprintf(_buffer, "AT+CIPSHUT\r\n");
    if (send_AT_command(_buffer, "\r\n",timeout) == 1)
    {
    	print("1");
        rx_buffer_clear();
        return 1;
    }

    sprintf(_buffer, "AT+SAPBR=0,1\r\n");
    if (send_AT_command(_buffer, "\r\n",timeout) == 1)
    {
    	print("2");
        rx_buffer_clear();
        return 1;
    }

    sprintf(_buffer, "AT+SAPBR=3,1,\"Contype\",\"GPRS\"\r\n");
    if (send_AT_command(_buffer, "OK\r\n",timeout) == 1)
    {
    	print("3");
        rx_buffer_clear();
        return 1;
    }

    sprintf(_buffer, "AT+SAPBR=1,1\r\n");
    if (send_AT_command(_buffer, "OK\r\n",20000) == 1)
    {
    	print("4");
        rx_buffer_clear();
        return 1;
    }
	return 0;
}
uint8_t httpGet(char* url){
	char _buffer[RX_BUFFER_SIZE];
	uint16_t timeout=10000;
	sprintf(_buffer, "AT+HTTPINIT\r\n");
    if (send_AT_command(_buffer, "OK\r\n",timeout) == 1)
    {
        rx_buffer_clear();
        return 1;
    }

    sprintf(_buffer, "AT+HTTPPARA=\"CID\",1\r\n");
    if (send_AT_command(_buffer, "OK\r\n",timeout) == 1)
    {
        rx_buffer_clear();
        return 1;
    }

    sprintf(_buffer, "AT+HTTPPARA=\"URL\",\"%s\"\r\n",url);
    if (send_AT_command(_buffer, "OK\r\n",timeout) == 1)
    {
        rx_buffer_clear();
        return 1;
    }

	sprintf(_buffer, "AT+HTTPACTION=0\r\n");
    if (send_AT_command(_buffer, "0,200",30000) == 1)
    {
        rx_buffer_clear();
        return 1;
    }

	sprintf(_buffer, "AT+HTTPREAD\r\n");
    if (send_AT_command(_buffer, "\r\n",timeout) == 1)
    {
        rx_buffer_clear();
        return 1;
    }
	strncpy(get_buffer,uart1_rx_buffer,100);

	sprintf(_buffer, "AT+HTTPTERM\r\n");
    if (send_AT_command(_buffer, "OK\r\n",timeout) == 1)
    {
        rx_buffer_clear();
        return 1;
    }
	return 0;
}
uint8_t initHttp(char* url ){
	char _buffer[RX_BUFFER_SIZE];
	uint16_t timeout=10000;
	sprintf(_buffer, "AT+HTTPTERM\r\n");
    if (send_AT_command(_buffer, "\r\n",timeout) == 1)
    {
    	print("0");
        rx_buffer_clear();
        return 1;
    }

	sprintf(_buffer, "AT+HTTPINIT\r\n");
    if (send_AT_command(_buffer, "OK\r\n",timeout) == 1)
    {
    	print("1");
        rx_buffer_clear();
        return 1;
    }

	sprintf(_buffer, "AT+HTTPPARA=\"CID\",1\r\n");
    if (send_AT_command(_buffer, "OK\r\n",timeout) == 1)
    {
    	print("2");
        rx_buffer_clear();
        return 1;
    }

	sprintf(_buffer, "AT+HTTPPARA=\"URL\",\"%s\"\r\n",url);
    if (send_AT_command(_buffer, "OK\r\n",timeout) == 1)
    {
    	print("3");
        rx_buffer_clear();
        return 1;
    }

	sprintf(_buffer,"AT+HTTPPARA=\"CONTENT\",\"application/x-www-form-urlencoded\"\r\n");
    if (send_AT_command(_buffer, "OK\r\n",timeout) == 1)
    {
    	print("4");
        rx_buffer_clear();
        return 1;
    }
	  return 0;
}
uint8_t postPayload(char* payload){
	char _buffer[RX_BUFFER_SIZE];
	uint16_t timeout=10000;

	sprintf(_buffer,"AT+HTTPDATA=%u,10000\r\n",strlen(payload));
    if (send_AT_command(_buffer, "DOWNLOAD\r\n",timeout) == 1)
    {
    	print("5");
        rx_buffer_clear();
        return 1;
    }

	sprintf(_buffer,"%s",payload);
    if (send_AT_command(_buffer, "OK\r\n",timeout) == 1)
    {
    	print("6");
        rx_buffer_clear();
        return 1;
    }

	sprintf(_buffer,"AT+HTTPACTION=1\r\n");
    if (send_AT_command(_buffer, "1,200,2\r\n",10000) == 1)
    {
    	print("7");
        rx_buffer_clear();
        return 1;
    }

	sprintf(_buffer,"AT+HTTPREAD\r\n");
    if (send_AT_command(_buffer, "OK\r\n",timeout) == 1)
    {
    	print("8");
        rx_buffer_clear();
        return 1;
    }
	return 0;
}
uint8_t termHttp(){
	char _buffer[RX_BUFFER_SIZE];
	uint16_t timeout=10000;

	sprintf(_buffer,"AT+HTTPTERM\r\n");
    if (send_AT_command(_buffer, "OK\r\n",timeout) == 1)
    {
        rx_buffer_clear();
        return 1;
    }
    return 0;
}
uint8_t send_AT_command (char *command, char *GSM_received_answer, uint16_t timeout)
{
//	  uint16_t timeout = 10000;

	  rx_buffer_clear();

	  send_string(command);

		while (timeout > 0)
		{
				if (strstr(uart1_rx_buffer, GSM_received_answer) != NULL)
				{
					  return 0;
				}

			  timeout -= 100;
			  HAL_Delay(50);
		}

		return 1;
}
uint8_t GSM_init (void)
{
	uint8_t ok = 0x00;

	uint8_t ret = 0x00;

	uint16_t timeout=10000;

	/*turn off echo*/

	ok = send_AT_command("ATE0\r\n", "OK\r\n",timeout);

	ret |= (ok << 0);



	/*access to network*/

	ok = send_AT_command("AT+CSQ\r\n", "+CSQ",timeout);

	ret |= (ok << 1);


	/*send in text mode*/

	ok = send_AT_command("AT+CMGF=1\r\n", "OK\r\n",timeout);

	ret |= (ok << 2);


	/*save sms in sim card*/

	ok = send_AT_command("AT+CNMI=2,1,0,0,0\r\n", "OK\r\n",timeout);

	ret |= (ok << 3);


	/*dellete all sms saved in sim memory*/

	ok = send_AT_command("AT+CMGDA=\"DEL ALL\"\r\n", "OK\r\n",timeout);

	ret |= (ok << 4);


	/*save setting*/

	ok = send_AT_command("AT&W\r\n", "OK\r\n",timeout);

	ret |= (ok << 5);



	if (ret == 0x3F)
	{
		ret = 1;
	}
	else
	{
		ret = 0;
	}


	rx_buffer_clear();

	HAL_UART_Receive_IT(&huart2, (uint8_t *)&uart1_rx_temp, 1);

	return ret;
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
