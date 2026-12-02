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
#include "system_adaptation.h"
#include "bsp_aht21_driver.h"
#include "Bsp_humi_temp_handler.h"
#include "iic_hal.h"
#include <stdio.h>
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

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
/* USER CODE BEGIN Variables */
void sensor_callback(void*argument);

humi_temp_event_t humi_temp_event = {
    .humi = 0,
    .temp = 0,
    .evet_type = TEMP_AND_HUMI,
    .life_time = 5000,
    .callback = sensor_callback
 };


void sensor_callback(void*argument)
{
   if(NULL == argument)
   {
#ifdef DEBUG
       DEBUG_OUT("sensor callback arg is null");
#endif
   }
   humi_temp_event_t* event = (humi_temp_event_t*)argument;
   printf("humi:%f\r\n",event->humi);
   printf("temp:%f\r\n",event->temp);

}
//书写DWT延时函数
void dwt_delay_init(void)
{
    CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;    // 使能 DWT 模块
    DWT->CYCCNT = 0;                                   // 清零计数器
    DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;               // 使能 cycle counter
}

void delay_us(uint32_t us)
{
    uint32_t start = DWT->CYCCNT;
    uint32_t ticks = us * (SystemCoreClock / 1000000);

    while ((DWT->CYCCNT - start) < ticks);
}

void delay_ms(uint32_t ms)
{
    while (ms--)
    {
        delay_us(1000);
    }
}

iic_bus_t AHT_bus = {
    .IIC_SCL_PIN  = SCL_Pin,
    .IIC_SCL_PORT = SCL_GPIO_Port,
    .IIC_SDA_PIN  = SDA_Pin,
    .IIC_SDA_PORT = SDA_GPIO_Port
};

//凑出接口
aht21_status_t (iic_init)          (void)
{
    IICInit(&AHT_bus);
    return AHT21_OK;
}

aht21_status_t (iic_deinit)        (void)
{
    //TODO:需要额外为底添加iic_deinit函数
    return AHT21_OK;
}
aht21_status_t (iic_start)         (void)
{
    IICStart(&AHT_bus);
    return AHT21_OK;
}
aht21_status_t (iic_stop)          (void)
{
    IICStop(&AHT_bus);
    return AHT21_OK;
}
aht21_status_t (iic_wait_ack)      (void)
{
    if(SUCCESS !=IICWaitAck(&AHT_bus))
    {
#ifdef DEBUG
        DEBUG_OUT("Timed out while waiting for ACK.");
#endif
    }
    return AHT21_OK;
}
aht21_status_t (iic_sent_ack)      (void)
{
    IICSendAck(&AHT_bus);
    return AHT21_OK;
}
aht21_status_t (iic_sent_no_ack)   (void)
{
    
    IICSendNotAck(&AHT_bus);
    return AHT21_OK;
}


aht21_status_t iic_read_byte(uint8_t addr,
                             uint8_t *pdata,
                             uint8_t size)
{
    uint8_t i;

    if ((NULL == pdata) || (0 == size))
    {

#ifdef DEBUG
        DEBUG_OUT("iic_read_byte pdata arg is null");
#endif
        return AHT21_ERRORPARAMETER;
    }

    IICStart(&AHT_bus);

    /* 发送设备读地址，例如 AHT21 的 0x71 */
    IICSendByte(&AHT_bus, addr);
    IICWaitAck(&AHT_bus);

    for (i = 0; i < size; i++)
    {
        pdata[i] = IICReceiveByte(&AHT_bus);

        /* 非最后一个字节，主机发送 ACK */
        if (i < (size - 1))
        {
            IICSendAck(&AHT_bus);
        }
        else
        {
            /* 最后一个字节，主机发送 NACK */
            IICSendNotAck(&AHT_bus);
        }
    }

    IICStop(&AHT_bus);

    return AHT21_OK;
}

aht21_status_t (iic_sent_byte)(uint8_t     addr,
                               uint8_t      cmd,
                                uint8_t  length,
                                uint8_t  *pdata)
{

    uint8_t i;

    if ((NULL == pdata) || (0 == length))
    {

#ifdef DEBUG
        DEBUG_OUT("iic_snet_byte function pdata arg is null");
#endif
        return AHT21_ERRORPARAMETER;
    }
        if(0!=IIC_Write_Multi_Byte(&AHT_bus,
                                   addr,
                                   cmd,
                                   length,
                                   pdata))
        {

#ifdef DEBUG
        DEBUG_OUT("NO ack");
#endif
        return AHT21_ERRORRESOURCE;
 
    }
    return AHT21_OK;
}

aht21_status_t (critical_enter)    (void)
{
    //TODO 关闭全局中断
    return AHT21_OK;
}
aht21_status_t (critical_exti)     (void)
{
    //TODO 开启全局中断
    return AHT21_OK;
}

aht21_status_t stm32_get_time_base(uint32_t* const time)
{
   *time = HAL_GetTick();
    return AHT21_OK;
}

aht21_status_t aht21_os_delay(uint32_t const ms)
{
    vTaskDelay(ms);
    return AHT21_OK;
}

aht21_get_time_base_t  get_time_base = {
    .pf_get_time_base = stm32_get_time_base
};

#ifdef OS_SUPPROT
aht21_os_delay_ms_t aht21_os_delay_ms = {
    .pf_os_delay = aht21_os_delay
};
#endif

aht21_iic_driver_interface_t stm32_iic_interface = {
    .pf_iic_init          = iic_init,
    .pf_iic_deinit        = iic_deinit,

    .pf_iic_start         = iic_start,
    .pf_iic_stop          = iic_stop,
    .pf_iic_wait_ack      = iic_wait_ack,

    .pf_iic_sent_ack      = iic_sent_ack,
    .pf_iic_sent_no_ack   = iic_sent_no_ack,

    .pf_iic_read_byte     = iic_read_byte,
    .pf_iic_write_byte    = iic_sent_byte,

    .pf_critical_enter    = critical_enter,
    .pf_critical_exti     = critical_exti,
};

aht21_need_arg_t aht21_need_arg = {
    .p_get_time_base = &get_time_base,
#ifdef OS_SUPPROT
    .pf_os_delay_ms = &aht21_os_delay_ms,
#endif
    .p_iic_port = &stm32_iic_interface
};


handler_humi_temp_status_t freertos_task_create(void * const task_code,
                                          const char * const task_name,
                                          uint32_t     task_stack_size,
                                      void     * const      parameters,
                                      uint32_t                priority,
                                       void    ** const   task_handler)
{
    handler_humi_temp_status_t ret = HANDLER_HUMI_TEMP_OK;
    
    if(NULL == task_code||
       NULL == task_name||
       NULL == parameters
       )
    {

#ifdef DEBUG
        DEBUG_OUT("arg is null");
#endif
        ret = HANDLER_HUMI_TEMP_ERRORPARAMETER;
        return ret;
    }

      if(pdPASS !=  xTaskCreate(task_code,
                                    task_name,
                        task_stack_size,
                             parameters,
                                 priority,
          (TaskHandle_t*)task_handler))
      {
#ifdef DEBUG
        DEBUG_OUT("task create fasle");
#endif
        ret = HANDLER_HUMI_TEMP_ERRORNOMEMORY;
        return ret;
       }

#ifdef DEBUG
        DEBUG_OUT("task create successful");
#endif
        return ret;

}

handler_humi_temp_status_t freertos_task_delete(void * const task_handler)
{

    handler_humi_temp_status_t ret = HANDLER_HUMI_TEMP_OK;
    if(NULL == task_handler)
    {
#ifdef DEBUG
        DEBUG_OUT("task _handler is null");
#endif
        ret =HANDLER_HUMI_TEMP_ERRORPARAMETER;
        return ret;
    }

    vTaskDelete((TaskHandle_t)task_handler);

#ifdef DEBUG
        DEBUG_OUT("task _handler is delete successfully");
#endif
 
    return ret;

}

handler_humi_temp_status_t freertos_queue_create(
                     const uint32_t  queue_lenth,
                  const uint32_t queue_item_size,
                void ** const     queue_handler)
{
     handler_humi_temp_status_t ret = HANDLER_HUMI_TEMP_OK;
    *queue_handler =  xQueueCreate(10,sizeof(uint32_t));

    if(NULL == *queue_handler)
    {

#ifdef DEBUG
        DEBUG_OUT("Queue create fasle");
#endif
        ret = HANDLER_HUMI_TEMP_ERRORRESOURCE;
        return ret;
    }

 #ifdef DEBUG
        DEBUG_OUT("Queue create successful");
#endif
    
    return ret;

}


handler_humi_temp_status_t freertos_queue_delete(void*const queue_handler)
{
    handler_humi_temp_status_t ret = HANDLER_HUMI_TEMP_OK;
    if(NULL == queue_handler)
    {
#ifdef DEBUG
        DEBUG_OUT("queue_handler is null");
#endif
        ret = HANDLER_HUMI_TEMP_ERRORPARAMETER;
        return ret;
    }

    vQueueDelete((QueueHandle_t)queue_handler);
    return ret;

}

handler_humi_temp_status_t freertos_queue_sent(
                 void *    const queue_handler,
                 void *    const         iteme,
                 uint32_t            time_out)
{

    handler_humi_temp_status_t ret = HANDLER_HUMI_TEMP_OK;
    if(NULL == queue_handler||NULL == iteme)
    {
#ifdef DEBUG
        DEBUG_OUT("queue_handler is null or iteme is null");
#endif
        ret = HANDLER_HUMI_TEMP_ERRORRESOURCE;
        return ret;
    }
    BaseType_t ret_queue = 0;
    ret_queue = xQueueSend((QueueHandle_t)queue_handler,iteme,time_out);
    if(pdTRUE != ret_queue)
    {

#ifdef DEBUG
        DEBUG_OUT("os queue sent is false");
#endif
        ret = HANDLER_HUMI_TEMP_ERRORRESOURCE;
        return ret;
 
    }
    
#ifdef DEBUG
        DEBUG_OUT("os queue sent is successful");
#endif
 
    return ret;


}

handler_humi_temp_status_t freertos_queue_recevie(
                       void * const queue_handler,
                       void * const         iteme,
                        uint32_t         time_out)
{

    handler_humi_temp_status_t ret = HANDLER_HUMI_TEMP_OK;
    if(NULL == queue_handler||NULL == iteme)
    {
#ifdef DEBUG
        DEBUG_OUT("queue_handler is null or iteme is null");
#endif
        ret = HANDLER_HUMI_TEMP_ERRORPARAMETER;
        return ret;
    }

    BaseType_t queue_ret = xQueueReceive((QueueHandle_t)queue_handler,
                                                              iteme,
                                                      time_out);
    if (pdTRUE != queue_ret)
    {
        
#ifdef DEBUG
        DEBUG_OUT("queue recevie is false");
#endif
        ret = HANDLER_HUMI_TEMP_ERRORRESOURCE;
        return ret;
    }
    
#ifdef DEBUG
        DEBUG_OUT("queue receive is successful");
#endif
 
    return ret;
}


handler_humi_temp_status_t freertos_delay_ms(const uint32_t ms)
{
    vTaskDelay(ms);
    return HANDLER_HUMI_TEMP_OK;
}

handler_humi_temp_status_t freertos_critical_enter(void)
{
#ifdef DEBUG
        DEBUG_OUT("critical enter");
#endif
 
    handler_humi_temp_status_t ret = HANDLER_HUMI_TEMP_OK;
	taskENTER_CRITICAL();
    return ret;

}
handler_humi_temp_status_t freertos_critical_exti(void)
{

#ifdef DEBUG
        DEBUG_OUT("critical exti");
#endif
 
    handler_humi_temp_status_t  ret = HANDLER_HUMI_TEMP_OK;
	taskEXIT_CRITICAL();
    return ret;

}

handler_humi_temp_status_t stm32_get_time_base2(uint32_t* const ticks)
{
    *ticks= HAL_GetTick();
    return HANDLER_HUMI_TEMP_OK;
   
}

bsp_humi_temp_task_handler_t os_task = {
    .pf_os_task_create = freertos_task_create,
    .pf_os_task_delete = freertos_task_delete
};

bsp_humi_temp_queue_handler_t os_queue = {
    .pf_os_queue_create = freertos_queue_create,
    .pf_os_queue_delete = freertos_queue_delete,
    .pf_os_queue_sent   = freertos_queue_sent,
    .pf_os_queue_recevie= freertos_queue_recevie
};

bsp_humi_temp_critical_handler_t os_critical = {
    .pf_os_critical_enter = freertos_critical_enter,
    .pf_os_critical_exti  = freertos_critical_exti
};

bsp_humi_temp_delay_handler_t os_delay = {
    .pf_os_delay_ms = freertos_delay_ms
};

bsp_humi_temp_handler_get_tick_t hal_get_tick = {
    .pf_get_tick = stm32_get_time_base2
};

//bsp_humi_temp_handler_t humi_temp_handler;

humi_temp_handler_need_arg_t input_need_arg = {
    .p_get_tick = &hal_get_tick,
    .p_os_critical = &os_critical,
    .p_os_delay = &os_delay,
    .p_os_task = &os_task,
    .p_os_queue = &os_queue
};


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

void* even_queue;
/* USER CODE END FunctionPrototypes */

void StartDefaultTask(void *argument);

void MX_FREERTOS_Init(void); /* (MISRA C 2004 rule 8.1) */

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
  QueueHandle_t test_queue = xQueueCreate(1,sizeof(humi_temp_event_t*));
  even_queue = test_queue;

if(pdPASS !=  xTaskCreate(humi_tmep_handler_thread,
                             "humi_tmep_handler_thread",
                             512,
                             &input_need_arg,
                             0,
                             NULL))
    {
#ifdef DEBUG
        DEBUG_OUT("task create fasle");
#endif
    } else
    {

#ifdef DEBUG
        DEBUG_OUT("task create successfully");
#endif
 
    }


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
  /* Infinite loop */
//  
//  system_adapt_init();
//  System_Adaptation_runtime_init();
//  Test1();
  uint8_t test = 1;
  for(;;)
  {
		
    
    humi_temp_event_t *event = &humi_temp_event;

    if (pdPASS != xQueueSend((QueueHandle_t)even_queue,
                             &event,
                             0))
    {
#ifdef DEBUG
        DEBUG_OUT("event queue send failed");
#endif
    }   
    osDelay(100);

  }
  /* USER CODE END StartDefaultTask */

}

/* Private application code --------------------------------------------------*/
/* USER CODE BEGIN Application */

/* USER CODE END Application */

