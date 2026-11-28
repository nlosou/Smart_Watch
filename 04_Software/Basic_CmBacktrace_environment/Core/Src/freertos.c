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
#include "iic_hal.h"
#include <stdio.h>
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

}
aht21_status_t (iic_start)         (void)
{

}
aht21_status_t (iic_stop)          (void)
{

}
aht21_status_t (iic_wait_ack)      (void)
{

}
aht21_status_t (iic_sent_ack)      (void)
{

}
aht21_status_t (iic_sent_no_ack)   (void)
{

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

}
aht21_status_t (critical_exti)     (void)
{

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

aht21_os_delay_ms_t aht21_os_delay_ms = {
    .pf_os_delay = aht21_os_delay
};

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

bsp_aht21_driver_t  aht21_driver;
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
  /* Infinite loop */
//  
//  system_adapt_init();
//  System_Adaptation_runtime_init();
//  Test1();
  humi_and_temp_t test_data = {0};
  bsp_aht21_driver_inst(&aht21_driver,
                        &get_time_base,
                        &stm32_iic_interface,
                        &aht21_os_delay_ms);

  aht21_driver.pf_init(&aht21_driver);
  for(;;)
  {
		
    aht21_driver.pf_read_hum_and_temp(&aht21_driver,&test_data);
    printf("temp:%f\r\n humi:%f\r\n",test_data.temp,test_data.humi);

    osDelay(1000);
  }
  /* USER CODE END StartDefaultTask */
}

/* Private application code --------------------------------------------------*/
/* USER CODE BEGIN Application */

/* USER CODE END Application */

