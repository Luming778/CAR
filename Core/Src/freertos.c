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
#include "platform_esp8266_AT.h"
#include "mqtt_config.h"
#include "mqtt_log.h"
#include "mqttclient.h"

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
void MQTT_Task(void*parm);
void voice_task(void * pvParameters );
/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
/* USER CODE BEGIN Variables */
TaskHandle_t  oled_handler;
TaskHandle_t  can_handler;

TaskHandle_t  voice_handler;
TaskHandle_t AT_pars_handle;//AT指令分析任务句柄

QueueHandle_t can_rx_queue;

extern uint8_t g_uart3_rx_char;   //串口3接收数据变量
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
//static char g_task_infor[200];
//void vApplicationIdleHook(void)
//{
//	vTaskList(g_task_infor);
//		for(int i = 0 ;i<16;i++)
//	{
//		printf("-");
//	}
//	printf("\n\r\n\r");
//	printf("%s\n\r",g_task_infor);
//}
/* USER CODE END 2 */

/**
  * @brief  FreeRTOS initialization
  * @param  None
  * @retval None
  */
void MX_FREERTOS_Init(void) {
  /* USER CODE BEGIN Init */
	AT_Init();//AT命令相关程序初始化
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
  BaseType_t ret;
	 // 进入临界区
  taskENTER_CRITICAL();
	ret = xTaskCreate(oled_task,"oled_task",200,NULL,14,&oled_handler);
  if(ret != pdPASS)
  {
     printf("oled_task create failed!\r\n");
  }
	ret = xTaskCreate(can_task,"can_task",128,NULL,13,&can_handler);
  if(ret != pdPASS)
  {
     printf("can_task create failed!\r\n");
  }
  ret = xTaskCreate(AT_Parse,"AT_parse",68,NULL,15,&AT_pars_handle);
  if(ret != pdPASS)
  {
     printf("AT_parse create failed!\r\n");
  }
	ret = xTaskCreate(MQTT_Task,"MQTT_Task",200,NULL,15,NULL);
  if(ret != pdPASS)
  {
     printf("MQTT_Task create failed!\r\n");
  }
  
	xTaskCreate(voice_task,"voice_task",128,NULL,10,&voice_handler);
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
	OLED_Printf(0,32,OLED_8X16,"车灯:");
	
	OLED_Update();
	uint16_t num=0;
	while(1)
	{
		num++;
		OLED_ShowNum(40,0,num,4,OLED_8X16);
		if(num>100)
		{
			num = 0;
		}
		 OLED_UpdateArea(40,0,32,32);
		// while(xQueueReceive(can_rx_queue, &msg, portMAX_DELAY) != pdPASS);
//		if(msg.data[0] == 0x10)
//		{
//			num++;
//			//OLED_Printf(40,32,OLED_8X16,"123'");
//			OLED_ShowNum(40,32,num,4,OLED_8X16);
//			printf("revecive\r\n");
//			OLED_UpdateArea(40,32,32,16);
//		}
		// OLED_ClearArea(40,0,32,32);
		// OLED_Printf(40,0,OLED_8X16,"关闭");
		// OLED_Printf(40,16,OLED_8X16,"开启");
	  // OLED_UpdateArea(40,0,32,32);
		// printf("%02x %02x %02x %2x\r\n",msg.data[0],msg.data[1],msg.data[2],msg.data[3]);
		vTaskDelay(1000);
	}
}


void can_task(void * pvParameters )
{

  printf("send test ...\n");

	// 发送报文
//	uint32_t stdID = 0x77f;
//	uint16_t stdID2 =0x768;
//	uint8_t * data = "abdc";
//  uint8_t * data2 = "111";
//	// 定义发送数据缓冲区，在基本信息的基础上拼接一个数字
//	uint8_t buffer[10] ={0} ;
//	uint32_t i = 10;
	while(1)
	{	
    // 拼接要发送的报文信息
		HAL_GPIO_TogglePin(GPIOB, GPIO_PIN_5);
		
		//CAN_SendMsg(stdID, data, strlen((char *)data));
		//CAN_SendMsg(stdID2, data2, strlen((char *)data2));
		//printf("send ok...\r\n");

		// 每隔1s发送一次报文
		  vTaskDelay(1000);
	}
}

void voice_task(void * pvParameters )
{
	while(1)
	{
		vTaskDelay(1000);
	}
}

static void MQTTSmart_handler(void* client, message_data_t* msg)
{
	(void) client;
	MQTT_LOG_I("-----------------------------------------------------------------------------------");
	MQTT_LOG_I("%s:%d %s()...\ntopic: %s\nmessage:%s", __FILE__, __LINE__, __FUNCTION__, msg->topic_name, (char*)msg->message->payload);
	MQTT_LOG_I("-----------------------------------------------------------------------------------");
	/*消息处理函数 eg.{led_on}*/	
}

void MQTT_Task(void*parm)
{
    int res;
    mqtt_client_t *client = NULL;
    
    printf("\nwelcome to mqttclient test...\r\n");
		HAL_UART_Receive_DMA(&huart3,&g_uart3_rx_char, 1); //开dma中断
	
    mqtt_log_init();

    client = mqtt_lease();
		mqtt_set_port(client, "1883");  //修改服务器端口
	
    mqtt_set_host(client, "10.60.14.76");  //修改服务器IP
    mqtt_set_client_id(client, random_string(10));
    mqtt_set_user_name(client, random_string(10));
    mqtt_set_password(client, random_string(10));
    mqtt_set_clean_session(client, 1);
		
		
    res = mqtt_connect(client);
		if(MQTT_SUCCESS_ERROR != res)
		{
			printf("MQTT Broker connect failed\r\n");
		}
		
    res =mqtt_subscribe(client, "MQTTSmart", QOS0, MQTTSmart_handler);
    if(MQTT_SUCCESS_ERROR != res)
		{
			printf("MQTT Broker subscribe topic1 failed\r\n");
		}
		
    vTaskDelete(NULL);
//		mqtt_message_t msg;
//		msg.qos = 0;
//    msg.payload = "test_task\r\n";
//    msg.payloadlen = strlen(msg.payload);
		while(1)
		{
//			mqtt_publish(client, "mcu_test", &msg);
			vTaskDelay(3000);
		}
}
/* USER CODE END Application */

