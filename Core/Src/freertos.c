/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * File Name          : freertos.c
  * Description        : Code for freertos applications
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
#include "FreeRTOS.h"
#include "task.h"
#include "main.h"
#include "cmsis_os.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "stm32f1xx_hal.h"
#include "can.h"
#include "usart.h"
#include "string.h"
#include "OLED.h"
#include "queue.h"
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */
void oled_task(void * pvParameters );
void can_task(void * pvParameters );
void wifi_task(void * pvParameters );
void voice_task(void * pvParameters );
/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
/* USER CODE BEGIN Variables */
TaskHandle_t  oled_handler;
TaskHandle_t  can_handler;
TaskHandle_t  wifi_handler;
TaskHandle_t  voice_handler;

QueueHandle_t can_rx_queue;
/* USER CODE END Variables */
/* Definitions for defaultTask */
osThreadId_t defaultTaskHandle;
const osThreadAttr_t defaultTask_attributes = {
  .name = "defaultTask",
  .stack_size = 128 * 4,
  .priority = (osPriority_t) osPriorityNormal,
};

/* Private function prototypes -----------------------------------------------*/
/* USER CODE BEGIN FunctionPrototypes */

/* USER CODE END FunctionPrototypes */

void StartDefaultTask(void *argument);

void MX_FREERTOS_Init(void); /* (MISRA C 2004 rule 8.1) */

/* Hook prototypes */
void vApplicationIdleHook(void);

/* USER CODE BEGIN 2 */
void vApplicationIdleHook( void )
{
   /* vApplicationIdleHook() will only be called if configUSE_IDLE_HOOK is set
   to 1 in FreeRTOSConfig.h. It will be called on each iteration of the idle
   task. It is essential that code added to this hook function never attempts
   to block in any way (for example, call xQueueReceive() with a block time
   specified, or call vTaskDelay()). If the application makes use of the
   vTaskDelete() API function (as this demo application does) then it is also
   important that vApplicationIdleHook() is permitted to return to its calling
   function, because it is the responsibility of the idle task to clean up
   memory allocated by the kernel to any task that has since been deleted. */
}
/* USER CODE END 2 */

/**
  * @brief  FreeRTOS initialization
  * @param  None
  * @retval None
  */
void MX_FREERTOS_Init(void) {
  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* USER CODE BEGIN RTOS_MUTEX */
  /* add mutexes, ... */
  /* USER CODE END RTOS_MUTEX */

  /* USER CODE BEGIN RTOS_SEMAPHORES */
  /* add semaphores, ... */
  /* USER CODE END RTOS_SEMAPHORES */

  /* USER CODE BEGIN RTOS_TIMERS */
  /* start timers, add new ones, ... */
  /* USER CODE END RTOS_TIMERS */

  /* USER CODE BEGIN RTOS_QUEUES */
  /* add queues, ... */
  /* USER CODE END RTOS_QUEUES */

  /* Create the thread(s) */
  /* creation of defaultTask */
  defaultTaskHandle = osThreadNew(StartDefaultTask, NULL, &defaultTask_attributes);

  /* USER CODE BEGIN RTOS_THREADS */
  /* add threads, ... */
  /* USER CODE END RTOS_THREADS */

  /* USER CODE BEGIN RTOS_EVENTS */
  /* add events, ... */
  /* USER CODE END RTOS_EVENTS */

}

/* USER CODE BEGIN Header_StartDefaultTask */
/**
  * @brief  Function implementing the defaultTask thread.
  * @param  argument: Not used
  * @retval None
  */
/* USER CODE END Header_StartDefaultTask */
void StartDefaultTask(void *argument)
{
	
  /* USER CODE BEGIN StartDefaultTask */
	 // 进入临界区
  taskENTER_CRITICAL();
	xTaskCreate(oled_task,"oled_task",128,NULL,4,&oled_handler);
	xTaskCreate(can_task,"can_task",128,NULL,3,&can_handler);
	xTaskCreate(wifi_task,"wifi_task",128,NULL,3,&wifi_handler);
	xTaskCreate(voice_task,"voice_task",128,NULL,1,&voice_handler);
	can_rx_queue = xQueueCreate(5, sizeof(CanMsg_t));
   // 退出临界区
  taskEXIT_CRITICAL();
	vTaskDelete(NULL);
  /* Infinite loop */
  for(;;)
  {
    osDelay(1);
  }
  /* USER CODE END StartDefaultTask */
}

/* Private application code --------------------------------------------------*/
/* USER CODE BEGIN Application */
void oled_task(void * pvParameters )
{
	CanMsg_t msg;
	OLED_Printf(0,0, OLED_8X16,"车窗:");
	OLED_Printf(0,16,OLED_8X16,"车门:");
	OLED_Printf(0,32,OLED_8X16,"车灯:1");
	
	OLED_Update();
//	uint16_t num=0;
	while(1)
	{
		while(xQueueReceive(can_rx_queue, &msg, portMAX_DELAY) != pdPASS);
//		if(msg.data[0] == 0x10)
//		{
//			num++;
//			//OLED_Printf(40,32,OLED_8X16,"123'");
//			OLED_ShowNum(40,32,num,4,OLED_8X16);
//			printf("revecive\r\n");
//			OLED_UpdateArea(40,32,32,16);
//		}
		OLED_ClearArea(40,0,32,32);
		OLED_Printf(40,0,OLED_8X16,"关闭");
		OLED_Printf(40,16,OLED_8X16,"开启");
	  OLED_UpdateArea(40,0,32,32);
		printf("%02x %02x %02x %2x\r\n",msg.data[0],msg.data[1],msg.data[2],msg.data[3]);
		//vTaskDelay(1000);
	}
}


void can_task(void * pvParameters )
{

  printf("send test ...\n");

	// 发送报文
	uint32_t stdID = 0x77f;
	uint16_t stdID2 =0x768;
	uint8_t * data = "abdc";
  uint8_t * data2 = "111";
	// 定义发送数据缓冲区，在基本信息的基础上拼接一个数字
	uint8_t buffer[10] ={0} ;
	 uint32_t i = 10;
	while(1)
	{	
    // 拼接要发送的报文信息
		
		
		CAN_SendMsg(stdID, data, strlen((char *)data));
		CAN_SendMsg(stdID2, data2, strlen((char *)data2));
		printf("send ok...\r\n");

		// 每隔1s发送一次报文
		  vTaskDelay(1000);
	}
}

void wifi_task(void * pvParameters )
{
	while(1)
	{
		HAL_GPIO_TogglePin(GPIOB,GPIO_PIN_5);
		 vTaskDelay(500);
	}
}
void voice_task(void * pvParameters )
{
	while(1)
	{
		vTaskDelay(1000);
	}
}
/* USER CODE END Application */

