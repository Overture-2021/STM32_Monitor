  /******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  * (c) CG2028 Teaching Team
  ******************************************************************************/


/*--------------------------- Includes ---------------------------------------*/
#include "main.h"
#include "../../Drivers/BSP/B-L4S5I-IOT01/stm32l4s5i_iot01_accelero.h"
#include "../../Drivers/BSP/B-L4S5I-IOT01/stm32l4s5i_iot01_tsensor.h"
#include "../../Drivers/BSP/B-L4S5I-IOT01/stm32l4s5i_iot01_hsensor.h"
#include "../../Drivers/BSP/B-L4S5I-IOT01/stm32l4s5i_iot01_gyro.h"
#include "../../Drivers/BSP/Components/es_wifi/es_wifi.h"
#include "seeedoled.h"
#include "seeedbuzzer.h"

#include "stdio.h"
#include "string.h"
#include <math.h>
#include <sys/stat.h>

I2C_HandleTypeDef hi2c1;

static void UART1_Init(void);
static void MX_I2C1_Init(void);
void Error_Handler(void);
void wifi_test_run(void);
ES_WIFI_Status_t TCPSendString(const char *text);

extern void initialise_monitor_handles(void);	// for semi-hosting support (printf). Will not be required if transmitting via UART

extern int mov_avg(int N, int* accel_buff); // asm implementation

int mov_avg_C(int N, int* accel_buff); // Reference C implementation

UART_HandleTypeDef huart1;

Button_TypeDef button;


int main(void)
{
	const int N=4;

	/* Reset of all peripherals, Initializes the Flash interface and the Systick. */
	HAL_Init();
	MX_I2C1_Init();
    SeeedOLED_Init();
    SeeedOLED_ClearDisplay();
    SeeedBuzzer_Init();
    wifi_test_run();
    (void)TCPSendString("Hello Alone");
    HAL_Delay(10000);
	/* UART initialization  */
	UART1_Init();



	/* Peripheral initializations using BSP functions */
	BSP_LED_Init(LED2);
	BSP_PB_Init(button, BUTTON_MODE_GPIO);
	BSP_ACCELERO_Init();
	BSP_GYRO_Init();
	BSP_HSENSOR_Init();

	/*Set the initial LED state to off*/
	BSP_LED_Off(LED2);

	int accel_buff_x[4]={0};
	int accel_buff_y[4]={0};
	int accel_buff_z[4]={0};
	int fall = 0;
	int jolt = 0;
	int time_lying = 0;
	int i=0;
	int push = 0;
	int delay_ms=100; //change delay time to suit your code
	int damp = 0;

	while (1)
	{

		BSP_LED_Toggle(LED2);		// This function helps to toggle the current LED state

		int16_t accel_data_i16[3] = { 0 };			// array to store the x, y and z readings of accelerometer
		/********Function call to read accelerometer values*********/
		BSP_ACCELERO_AccGetXYZ(accel_data_i16);

		//Copy the values over to a circular style buffer
		accel_buff_x[i%4]=accel_data_i16[0]; //acceleration along X-Axis
		accel_buff_y[i%4]=accel_data_i16[1]; //acceleration along Y-Axis
		accel_buff_z[i%4]=accel_data_i16[2]; //acceleration along Z-Axis


		// ********* Read gyroscope values *********/
		float gyro_data[3]={0.0};
		float* ptr_gyro=gyro_data;
		BSP_GYRO_GetXYZ(ptr_gyro);

		//The output of gyro has been made to display in dps(degree per second)
		float gyro_velocity[3]={0.0};
		gyro_velocity[0]=(gyro_data[0]*1.0/(1000));
		gyro_velocity[1]=(gyro_data[1]*1.0/(1000));
		gyro_velocity[2]=(gyro_data[2]*1.0/(1000));

		float h_data;
		h_data = BSP_HSENSOR_ReadHumidity();


		//Preprocessing the filtered outputs  The same needs to be done for the output from the C program as well
		//float accel_filt_asm[3]={0}; // final value of filtered acceleration values

		//accel_filt_asm[0]= (float)mov_avg(N,accel_buff_x) * (9.8/1000.0f);
		//accel_filt_asm[1]= (float)mov_avg(N,accel_buff_y) * (9.8/1000.0f);
		//accel_filt_asm[2]= (float)mov_avg(N,accel_buff_z) * (9.8/1000.0f);


		//Preprocessing the filtered outputs  The same needs to be done for the output from the assembly program as well
		float accel_filt_c[3]={0};

		accel_filt_c[0]=(float)mov_avg_C(N,accel_buff_x) * (9.8/1000.0f);
		accel_filt_c[1]=(float)mov_avg_C(N,accel_buff_y) * (9.8/1000.0f);
		accel_filt_c[2]=(float)mov_avg_C(N,accel_buff_z) * (9.8/1000.0f);
		float accel_vector_magnitude = sqrtf((accel_filt_c[0] * accel_filt_c[0]) +
				(accel_filt_c[1] * accel_filt_c[1]) +
				(accel_filt_c[2] * accel_filt_c[2]));

		//float gyro_filt_c[3]={0};
		float gyro_vector_magnitude = sqrtf((gyro_velocity[0] * gyro_velocity[0]) +
				(gyro_velocity[1] * gyro_velocity[1]) +
				(gyro_velocity[2] * gyro_velocity[2]));

		//Rainy days logic
		if (h_data > 50.0f && !damp) {
			damp = 1;
			SeeedOLED_SetTextXY(5, 0);
			SeeedOLED_PutString("Rainy! Careful:)");
		} else if (h_data <= 50.0f && damp) {
			damp = 0;
			SeeedOLED_SetTextXY(5, 0);
			SeeedOLED_PutString("                ");
		}


		// Fall detection logic
		if (!jolt && accel_vector_magnitude < 8.0f && gyro_vector_magnitude > 100.0f) {
			jolt = 1; // Fall detected
		}
		if(jolt){

			if(time_lying==0){
				SeeedOLED_ClearDisplay();
				SeeedOLED_SetTextXY(0, 0);
				SeeedOLED_PutString("  Did you fall?");
				SeeedOLED_SetTextXY(1, 0);
				SeeedOLED_PutString("Press button to");
				SeeedOLED_SetTextXY(2, 0);
				SeeedOLED_PutString("confirm health");
				SeeedBuzzer_Alert(100,100);
			}

			if(time_lying>50 && time_lying != 100){
				if(fall==0) SeeedOLED_ClearDisplay();
				SeeedOLED_SetTextXY(0, 0);
				SeeedOLED_PutString("Fall Detected");
				(void)TCPSendString("FALL!!!!!");
				SeeedBuzzer_Beep(500);
				fall = 1;
				time_lying = 100;
			}
			else{
				time_lying+=1;
			}
		}
		else{

			SeeedOLED_SetTextXY(0, 0);
			SeeedOLED_PutString("Alive");
		}


		push = BSP_PB_GetState(button);
		if (!push){
			SeeedOLED_ClearDisplay();
			SeeedOLED_SetTextXY(0, 0);
			SeeedOLED_PutString("CLR");
			HAL_Delay(1000);
			fall = 0;
			jolt = 0;
			time_lying=0;
		}
		// End of fall detection logic

		/***************************UART transmission*******************************************/
		char buffer[150]; // Create a buffer large enough to hold the text

		/******Transmitting results of C execution over UART*********/
		if(i>=3)
		{
			// 1. First printf() Equivalent
			sprintf(buffer, "Moving Average Filtered accelerometer readings:\r\n");
			HAL_UART_Transmit(&huart1, (uint8_t*)buffer, strlen(buffer), HAL_MAX_DELAY);

			// 2. Second printf() (with Floats) Equivalent
			// Note: Requires -u _printf_float to be enabled in Linker settings
			sprintf(buffer, "Averaged X : %f; Averaged Y : %f; Averaged Z : %f;\r\n",
					accel_filt_c[0], accel_filt_c[1], accel_filt_c[2]);
			HAL_UART_Transmit(&huart1, (uint8_t*)buffer, strlen(buffer), HAL_MAX_DELAY);

			sprintf(buffer, "Acceleration vector magnitude : %f;\r\n", accel_vector_magnitude);
			HAL_UART_Transmit(&huart1, (uint8_t*)buffer, strlen(buffer), HAL_MAX_DELAY);

			/******Transmitting results of asm execution over UART*********/

			// 1. First printf() Equivalent
			/*
			sprintf(buffer, "Results of assembly execution for filtered accelerometer readings:\r\n");
			HAL_UART_Transmit(&huart1, (uint8_t*)buffer, strlen(buffer), HAL_MAX_DELAY);

			// 2. Second printf() (with Floats) Equivalent
			// Note: Requires -u _printf_float to be enabled in Linker settings
			sprintf(buffer, "Averaged X : %f; Averaged Y : %f; Averaged Z : %f;\r\n",
					accel_filt_asm[0], accel_filt_asm[1], accel_filt_asm[2]);
			HAL_UART_Transmit(&huart1, (uint8_t*)buffer, strlen(buffer), HAL_MAX_DELAY);
			*/
			/******Transmitting Gyroscope readings over UART*********/

			// 1. First printf() Equivalent
			sprintf(buffer, "Gyroscope sensor readings:\r\n");
			HAL_UART_Transmit(&huart1, (uint8_t*)buffer, strlen(buffer), HAL_MAX_DELAY);

			// 2. Second printf() (with Floats) Equivalent
			// Note: Requires -u _printf_float to be enabled in Linker settings
			sprintf(buffer, "Averaged X : %f; Averaged Y : %f; Averaged Z : %f;\r\n\n",
					gyro_velocity[0], gyro_velocity[1], gyro_velocity[2]);
			HAL_UART_Transmit(&huart1, (uint8_t*)buffer, strlen(buffer), HAL_MAX_DELAY);

			sprintf(buffer, "Gyroscope vector magnitude : %f;\r\n\n", gyro_vector_magnitude);
			HAL_UART_Transmit(&huart1, (uint8_t*)buffer, strlen(buffer), HAL_MAX_DELAY);

			sprintf(buffer, "Humidity sensor readings : %f;\r\n\n", h_data);
			HAL_UART_Transmit(&huart1, (uint8_t*)buffer, strlen(buffer), HAL_MAX_DELAY);

			sprintf(buffer, "Fall detected : %d;\r\n\n", fall);
			HAL_UART_Transmit(&huart1, (uint8_t*)buffer, strlen(buffer), HAL_MAX_DELAY);

			sprintf(buffer, "Pushbutton : %d;\r\n\n", push);
			HAL_UART_Transmit(&huart1, (uint8_t*)buffer, strlen(buffer), HAL_MAX_DELAY);
		}

		HAL_Delay(delay_ms);	// 100 ms delay

		i++;

		// ********* Fall detection *********/
		// write your program from here:


	}


}



int mov_avg_C(int N, int* accel_buff)
{ 	// The implementation below is inefficient and meant only for verifying your results.
	int result=0;
	for(int i=0; i<N;i++)
	{
		result+=accel_buff[i];
	}

	result=result/4;

	return result;
}

static void UART1_Init(void)
{
        /* Pin configuration for UART. BSP_COM_Init() can do this automatically */
        __HAL_RCC_GPIOB_CLK_ENABLE();
         __HAL_RCC_USART1_CLK_ENABLE();

        GPIO_InitTypeDef GPIO_InitStruct = {0};
        GPIO_InitStruct.Alternate = GPIO_AF7_USART1;
        GPIO_InitStruct.Pin = GPIO_PIN_7|GPIO_PIN_6;
        GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
        GPIO_InitStruct.Pull = GPIO_NOPULL;
        GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
        HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

        /* Configuring UART1 */
        huart1.Instance = USART1;
        huart1.Init.BaudRate = 115200;
        huart1.Init.WordLength = UART_WORDLENGTH_8B;
        huart1.Init.StopBits = UART_STOPBITS_1;
        huart1.Init.Parity = UART_PARITY_NONE;
        huart1.Init.Mode = UART_MODE_TX_RX;
        huart1.Init.HwFlowCtl = UART_HWCONTROL_NONE;
        huart1.Init.OverSampling = UART_OVERSAMPLING_16;
        huart1.Init.OneBitSampling = UART_ONE_BIT_SAMPLE_DISABLE;
        huart1.AdvancedInit.AdvFeatureInit = UART_ADVFEATURE_NO_INIT;
        if (HAL_UART_Init(&huart1) != HAL_OK)
        {
          while(1);
        }

}

static void MX_I2C1_Init(void)
{
    RCC_PeriphCLKInitTypeDef periph_clk_init = {0};
    GPIO_InitTypeDef gpio_init = {0};

    periph_clk_init.PeriphClockSelection = RCC_PERIPHCLK_I2C1;
    periph_clk_init.I2c1ClockSelection = RCC_I2C1CLKSOURCE_PCLK1;
    if (HAL_RCCEx_PeriphCLKConfig(&periph_clk_init) != HAL_OK) {
        Error_Handler();
    }

    __HAL_RCC_GPIOB_CLK_ENABLE();
    __HAL_RCC_I2C1_CLK_ENABLE();

    gpio_init.Pin = GPIO_PIN_8 | GPIO_PIN_9;
    gpio_init.Mode = GPIO_MODE_AF_OD;
    gpio_init.Pull = GPIO_PULLUP;
    gpio_init.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
    gpio_init.Alternate = GPIO_AF4_I2C1;
    HAL_GPIO_Init(GPIOB, &gpio_init);

    hi2c1.Instance = I2C1;
    hi2c1.Init.Timing = 0x00303D5B;
    hi2c1.Init.OwnAddress1 = 0;
    hi2c1.Init.AddressingMode = I2C_ADDRESSINGMODE_7BIT;
    hi2c1.Init.DualAddressMode = I2C_DUALADDRESS_DISABLE;
    hi2c1.Init.OwnAddress2 = 0;
    hi2c1.Init.OwnAddress2Masks = I2C_OA2_NOMASK;
    hi2c1.Init.GeneralCallMode = I2C_GENERALCALL_DISABLE;
    hi2c1.Init.NoStretchMode = I2C_NOSTRETCH_DISABLE;
    if (HAL_I2C_Init(&hi2c1) != HAL_OK) {
        Error_Handler();
    }
    if (HAL_I2CEx_ConfigAnalogFilter(&hi2c1, I2C_ANALOGFILTER_ENABLE) != HAL_OK) {
        Error_Handler();
    }
}

void Error_Handler(void)
{
    __disable_irq();
    while (1) {
    }
}

// Do not modify these lines of code. They are written to supress UART related warnings
int _read(int file, char *ptr, int len) { return 0; }
int _fstat(int file, struct stat *st) { return 0; }
int _lseek(int file, int ptr, int dir) { return 0; }
int _isatty(int file) { return 1; }
int _close(int file) { return -1; }
int _getpid(void) { return 1; }
int _kill(int pid, int sig) { return -1; }

