/* Copyright (C) 
 * 2026 - Noser
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * as published by the Free Software Foundation; either version 2
 * of the License, or (at your option) any later version.
 * 
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 * 
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 59 Temple Place - Suite 330, Boston, MA  02111-1307, USA.
 * ))
 * @file system_adaptation.c
 *
 * @brief 
 * 1.2v:增加aht21,humi_and_temp headler的适配
 * @author Noser
 * @version 1.2
 * @date 2026-11-20
 */

//**********************************Includes**********************************//

#include "system_adaptation.h"

//**********************************Includes**********************************//


//**********************************Defines***********************************//

#define KEEP_SYMBOL __attribute__((used))

#define FLASH_LED_HANDLER_ADDR (0x08060000UL)

#define FLASH_LED_DRIVE_ADDR   (0x08060054UL)

//*********************************Variables**********************************//
__attribute__ ((used,section("bsp_target")))
static bsp_led_handler_t test_handler ;

__attribute__ ((used,section("bsp_target")))
static bsp_led_drive_t   led_driver1;

bsp_led_handler_runtime_t handler_runtime;

void* even_queue;

extern humi_temp_event_t humi_temp_event;

//*********************************Variables**********************************//

//********************Board Support and Bus Configuration*********************//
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

iic_bus_t iic_bus = {
    .IIC_SCL_PIN  = SCL_Pin,
    .IIC_SCL_PORT = SCL_GPIO_Port,
    .IIC_SDA_PIN  = SDA_Pin,
    .IIC_SDA_PORT = SDA_GPIO_Port
};

//************************LED Driver Adapter Functions************************//
LED_status_t led_on(void)
{

#ifdef DEBUG
        DEBUG_OUT("led on");
#endif

    return LED_OK;
}
LED_status_t led_off(void)
{
#ifdef DEBUG
        DEBUG_OUT("led off");
#endif

    return LED_OK;
}

LED_status_t FreeRTOS_delay_ms(const uint32_t time)
{
    vTaskDelay(time);
    return LED_OK;
}

LED_status_t get_time_test(uint32_t* const time)
{
    *time = HAL_GetTick();
    return LED_OK;
}

//**********************LED Handler OS Adapter Functions**********************//
/* 创建 FreeRTOS 队列 */
HANDLER_LED_status_t (os_queue_create)(const uint32_t  queue_lenth,
                                          const uint32_t queue_item_size,
                                         void ** const     queue_handler)
{

    HANDLER_LED_status_t ret = HANDLER_LED_OK;
    *queue_handler =  xQueueCreate(10,sizeof(uint32_t));

    if(NULL == *queue_handler)
    {

#ifdef DEBUG
        DEBUG_OUT("Queue create fasle");
#endif
        ret = HANDLER_LED_ERRORNOMEMORY;
        return ret;
    }

 #ifdef DEBUG
        DEBUG_OUT("Queue create successful");
#endif
    
    return ret;

}

HANDLER_LED_status_t os_delay_ms(const uint32_t time)
{
    vTaskDelay(time);
    return HANDLER_LED_OK;
}
/* 删除 FreeRTOS 队列 */
HANDLER_LED_status_t (os_queue_delete)(void * const queue_handler)
{
    HANDLER_LED_status_t ret = HANDLER_LED_OK;
    if(NULL == queue_handler)
    {
#ifdef DEBUG
        DEBUG_OUT("queue_handler is null");
#endif
        ret = HANDLER_LED_ERRORRESOURCE;
        return ret;
    }

    vQueueDelete((QueueHandle_t)queue_handler);
    return ret;
}

/* 向 FreeRTOS 队列发送数据 */
HANDLER_LED_status_t (os_queue_sent)(void * const queue_handler,
                                     void * const         iteme,
                                     uint32_t          time_out)
{
    HANDLER_LED_status_t ret = HANDLER_LED_OK;
    if(NULL == queue_handler||NULL == iteme)
    {
#ifdef DEBUG
        DEBUG_OUT("queue_handler is null or iteme is null");
#endif
        ret = HANDLER_LED_ERRORRESOURCE;
        return ret;
    }
    BaseType_t ret_queue = 0;
    ret_queue = xQueueSend((QueueHandle_t)queue_handler,iteme,time_out);
    if(pdTRUE != ret_queue)
    {

#ifdef DEBUG
        DEBUG_OUT("os queue sent is false");
#endif
        ret = HANDLER_LED_ERRORRESOURCE;
        return ret;
 
    }
    
#ifdef DEBUG
        DEBUG_OUT("os queue sent is successful");
#endif
 
    return ret;

}

/* 从 FreeRTOS 队列接收数据 */
HANDLER_LED_status_t (os_queue_recevie)(void * const queue_handler,
                                        void * const         iteme,
                                         uint32_t         time_out)
{

    HANDLER_LED_status_t ret = HANDLER_LED_OK;
    if(NULL == queue_handler||NULL == iteme)
    {
#ifdef DEBUG
        DEBUG_OUT("queue_handler is null or iteme is null");
#endif
        ret = HANDLER_LED_ERRORRESOURCE;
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
        ret = HANDLER_LED_ERRORRESOURCE;
        return ret;
    }
    
#ifdef DEBUG
        DEBUG_OUT("queue receive is successful");
#endif
 
    return ret;
    
}

/* 进入临界区 */
HANDLER_LED_status_t  (os_critical_enter)(void)
{
#ifdef DEBUG
        DEBUG_OUT("critical enter");
#endif
 
    HANDLER_LED_status_t ret = HANDLER_LED_OK;
	taskENTER_CRITICAL();
    return ret;
}

/* 退出临界区 */
HANDLER_LED_status_t  (os_critical_exti)(void)
{

#ifdef DEBUG
        DEBUG_OUT("critical exti");
#endif
 
    HANDLER_LED_status_t ret = HANDLER_LED_OK;
	taskEXIT_CRITICAL();
    return ret;
}


/* 获取系统时基 */
HANDLER_LED_status_t (handler_get_time_base)(uint32_t* const time)
{
    HANDLER_LED_status_t ret = HANDLER_LED_OK;
    if(NULL == time)
    {
#ifdef DEBUG
    DEBUG_OUT("pointer is null");
#endif
    ret = HANDLER_LED_ERRORRESOURCE;
    return ret;
    }

     *time = xTaskGetTickCount();
     return ret;
}

HANDLER_LED_status_t handler_led_os_task_create(
                                              void * const       task_code,
                                              const char * const task_name,
                                              uint32_t     task_stack_size,
                                          void     * const      parameters,
                                          uint32_t                priority,
                                          void    **const     task_handler)

{

    HANDLER_LED_status_t ret = HANDLER_LED_OK;
    
    if(NULL == task_code||
       NULL == task_name||
       NULL == parameters
       )
    {

#ifdef DEBUG
        DEBUG_OUT("arg is null");
#endif
        ret = HANDLER_LED_ERRORPARAMETER;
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
        ret = HANDLER_LED_ERRORNOMEMORY;
        return ret;
 
       }

#ifdef DEBUG
        DEBUG_OUT("task create successful");
#endif

        return ret;
}

HANDLER_LED_status_t os_task_delete(void * const task_handler)
{
    HANDLER_LED_status_t ret = HANDLER_LED_OK;
    if(NULL == task_handler)
    {
#ifdef DEBUG
        DEBUG_OUT("task _handler is null");
#endif
        ret = HANDLER_LED_ERRORRESOURCE;
        return ret;
    }

    vTaskDelete((TaskHandle_t)task_handler);

#ifdef DEBUG
        DEBUG_OUT("task _handler is delete successfully");
#endif
 
    return ret;
}

sht3x_status_t sht3x_iic_init         (void)
{
    IICInit(&iic_bus);
    return SHT3X_OK;
}

sht3x_status_t sht3x_iic_deinit        (void)
{
    //TODO:需要额外为底添加iic_deinit函数
    return SHT3X_OK;
}
sht3x_status_t sht3x_iic_start         (void)
{
    IICStart(&iic_bus);
    return SHT3X_OK;
}
sht3x_status_t sht3x_iic_stop          (void)
{
    IICStop(&iic_bus);
    return SHT3X_OK;
}
sht3x_status_t sht3x_iic_wait_ack      (void)
{
    if(SUCCESS !=IICWaitAck(&iic_bus))
    {
#ifdef DEBUG
        DEBUG_OUT("Timed out while waiting for ACK.");
#endif
    }
    return SHT3X_OK;
}
sht3x_status_t sht3x_iic_sent_ack      (void)
{
    IICSendAck(&iic_bus);
    return SHT3X_OK;
}
sht3x_status_t sht3x_iic_sent_no_ack   (void)
{
    
    IICSendNotAck(&iic_bus);
    return SHT3X_OK;
}


sht3x_status_t sht3x_iic_read_byte(uint8_t addr,
                             uint8_t *pdata,
                             uint8_t size)
{
    uint8_t i;

    if ((NULL == pdata) || (0 == size))
    {

#ifdef DEBUG
        DEBUG_OUT("iic_read_byte pdata arg is null");
#endif
        return SHT3X_ERRORPARAMETER;
    }

    IICStart(&iic_bus);

    /* 发送设备读地址，例如 SHT3X 的 0x71 */
    IICSendByte(&iic_bus, addr);
    IICWaitAck(&iic_bus);

    for (i = 0; i < size; i++)
    {
        pdata[i] = IICReceiveByte(&iic_bus);

        /* 非最后一个字节，主机发送 ACK */
        if (i < (size - 1))
        {
            IICSendAck(&iic_bus);
        }
        else
        {
            /* 最后一个字节，主机发送 NACK */
            IICSendNotAck(&iic_bus);
        }
    }

    IICStop(&iic_bus);

    return SHT3X_OK;
}

sht3x_status_t sht3x_iic_sent_byte(uint8_t     addr,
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
        return SHT3X_ERRORPARAMETER;
    }
        if(0!=IIC_Write_Multi_Byte(&iic_bus,
                                   addr,
                                   cmd,
                                   length,
                                   pdata))
        {

#ifdef DEBUG
        DEBUG_OUT("NO ack");
#endif
        return SHT3X_ERRORRESOURCE;
 
    }
    return SHT3X_OK;
}

sht3x_status_t sht3x_critical_enter    (void)
{
    //TODO 关闭全局中断
    return SHT3X_OK;
}
sht3x_status_t sht3x_critical_exti     (void)
{
    //TODO 开启全局中断
    return SHT3X_OK;
}

sht3x_status_t sht3x_get_time_base(uint32_t* const time)
{
   *time = HAL_GetTick();
    return SHT3X_OK;
}

sht3x_status_t sht3x_os_delay(uint32_t const ms)
{
    vTaskDelay(ms);
    return SHT3X_OK;
}
//*********************AHT21 IIC and OS Adapter Functions*********************//
// AHT21 驱动依赖的底层 I2C 与 OS 适配函数。
aht21_status_t (iic_init)          (void)
{
    IICInit(&iic_bus);
    return AHT21_OK;
}

aht21_status_t (iic_deinit)        (void)
{
    //TODO:需要额外为底添加iic_deinit函数
    return AHT21_OK;
}
aht21_status_t (iic_start)         (void)
{
    IICStart(&iic_bus);
    return AHT21_OK;
}
aht21_status_t (iic_stop)          (void)
{
    IICStop(&iic_bus);
    return AHT21_OK;
}
aht21_status_t (iic_wait_ack)      (void)
{
    if(SUCCESS !=IICWaitAck(&iic_bus))
    {
#ifdef DEBUG
        DEBUG_OUT("Timed out while waiting for ACK.");
#endif
    }
    return AHT21_OK;
}
aht21_status_t (iic_sent_ack)      (void)
{
    IICSendAck(&iic_bus);
    return AHT21_OK;
}
aht21_status_t (iic_sent_no_ack)   (void)
{
    
    IICSendNotAck(&iic_bus);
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

    IICStart(&iic_bus);

    /* 发送设备读地址，例如 AHT21 的 0x71 */
    IICSendByte(&iic_bus, addr);
    IICWaitAck(&iic_bus);

    for (i = 0; i < size; i++)
    {
        pdata[i] = IICReceiveByte(&iic_bus);

        /* 非最后一个字节，主机发送 ACK */
        if (i < (size - 1))
        {
            IICSendAck(&iic_bus);
        }
        else
        {
            /* 最后一个字节，主机发送 NACK */
            IICSendNotAck(&iic_bus);
        }
    }

    IICStop(&iic_bus);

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
        if(0!=IIC_Write_Multi_Byte(&iic_bus,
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

//*******************HumiTemp Handler OS Adapter Functions********************//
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

handler_humi_temp_status_t freertos_task_delete_self(void)
{

    handler_humi_temp_status_t ret = HANDLER_HUMI_TEMP_OK;
    vTaskDelete(NULL);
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



//********************Function Pointer Interface Bindings*********************//
//************************LED Driver Interface Binding************************//
/**
 * @brief LED 操作实例。
 */
 KEEP_SYMBOL led_operation_t led_test_operation = {
    .pf_led_on = led_on,
    .pf_led_off = led_off
};


/**
 * @brief OS 延时接口实例。
 */
 KEEP_SYMBOL os_api_t os_test = {
    .pf_os_delay_ms = FreeRTOS_delay_ms,
};


/**
 * @brief 时基获取接口实例。
 */
 KEEP_SYMBOL get_time_base_t get_time_base_test = {
    .pf_get_time_base = get_time_test
};

//***********************LED Handler Interface Binding************************//
/**
 * @brief handler OS 延时接口实例。
 */
 KEEP_SYMBOL handler_led_os_delay_t      led_handler_os_delay      = {
    .pf_os_delay_ms   = os_delay_ms,
};

/**
 * @brief handler 时基获取接口实例。
 */
KEEP_SYMBOL handler_led_get_time_base_t led_handler_get_time_base = {
    .pf_get_time_base = handler_get_time_base
};

/**
 * @brief handler OS 队列接口实例。
 */
KEEP_SYMBOL handler_led_os_queue_t     led_handler_os_queue       = {
    .pf_os_queue_create  = os_queue_create,
    .pf_os_queue_delete  = os_queue_delete,
    .pf_os_queue_recevie = os_queue_recevie,
    .pf_os_queue_sent    = os_queue_sent
};

/**
 * @brief handler OS 临界区接口实例。
 */
 KEEP_SYMBOL handler_led_os_critical_t  led_handler_os_critical    = {
    .pf_os_critical_enter = os_critical_enter,
    .pf_os_critical_exti  = os_critical_exti
};

/**
 * @brief handler OS 任务接口实例。
 */
 KEEP_SYMBOL handler_led_os_task_t      led_handler_os_task        = {
    .pf_os_task_create = handler_led_os_task_create,
    .pf_os_task_delete = os_task_delete,
};

//**************************AHT21 Interface Binding***************************//
/**
 * @brief AHT21 使用的 STM32 HAL 系统时基接口。
 */
aht21_get_time_base_t  get_time_base = {
    .pf_get_time_base = stm32_get_time_base
};

#ifdef OS_SUPPROT
/**
 * @brief AHT21 使用的 FreeRTOS 延时接口。
 */
aht21_os_delay_ms_t aht21_os_delay_ms = {
    .pf_os_delay = aht21_os_delay
};
#endif

/**
 * @brief 将 AHT21 I2C 操作绑定到 STM32 软件 I2C 适配函数。
 */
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

/**
 * @brief AHT21 驱动实例化所需的系统接口集合。
 */
aht21_need_arg_t aht21_need_arg = {
    .p_get_time_base = &get_time_base,
#ifdef OS_SUPPROT
    .pf_os_delay_ms = &aht21_os_delay_ms,
#endif
    .p_iic_port = &stm32_iic_interface
};

//**************************sht3x Interface Binding***************************//
/**
 * @brief sht3x 使用的 STM32 HAL 系统时基接口。
 */
sht3x_get_time_base_t  s_sht3x_get_time_base = {
    .pf_get_time_base = sht3x_get_time_base
};

#ifdef OS_SUPPROT
/**
 * @brief sht3x 使用的 FreeRTOS 延时接口。
 */
sht3x_os_delay_ms_t s_sht3x_os_delay_ms = {
    .pf_os_delay =sht3x_os_delay
};
#endif

/**
 * @brief 将 sht3x I2C 操作绑定到 STM32 软件 I2C 适配函数。
 */
sht3x_iic_driver_interface_t s_sht3x_iic_interface = {
    .pf_iic_init          = sht3x_iic_init,
    .pf_iic_deinit        = sht3x_iic_deinit,

    .pf_iic_start         = sht3x_iic_start,
    .pf_iic_stop          = sht3x_iic_stop,
    .pf_iic_wait_ack      = sht3x_iic_wait_ack,

    .pf_iic_sent_ack      = sht3x_iic_sent_ack,
    .pf_iic_sent_no_ack   = sht3x_iic_sent_no_ack,

    .pf_iic_read_byte     = sht3x_iic_read_byte,
    .pf_iic_write_byte    = sht3x_iic_sent_byte,

    .pf_critical_enter    = sht3x_critical_enter,
    .pf_critical_exti     = sht3x_critical_exti,
};

/**
 * @brief sht3x 驱动实例化所需的系统接口集合。
 */
sht3x_need_arg_t sht3x_need_arg = {
    .p_get_time_base = &s_sht3x_get_time_base,
#ifdef OS_SUPPROT
    .pf_os_delay_ms = &s_sht3x_os_delay_ms,
#endif
    .p_iic_port = &s_sht3x_iic_interface
};

//*********************HumiTemp Handler Interface Binding*********************//
/**
 * @brief 温湿度 handler 的 FreeRTOS 任务、队列、临界区、延时和时基接口绑定。
 */
bsp_humi_temp_task_handler_t os_task = {
    .pf_os_task_create      = freertos_task_create,
    .pf_os_task_delete      = freertos_task_delete,
    .pf_os_task_delete_self = freertos_task_delete_self
};

bsp_humi_temp_queue_handler_t os_queue = {
    .pf_os_queue_create  = freertos_queue_create,
    .pf_os_queue_delete  = freertos_queue_delete,
    .pf_os_queue_sent    = freertos_queue_sent,
    .pf_os_queue_recevie = freertos_queue_recevie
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

//*******************Application Initialization and Runtime*******************//
/**
 * @brief 初始化系统适配层。
 *
 * 依次实例化 LED 驱动与 LED handler。
 * @return ADAPT_OK 成功；ADAPT_ERRORRESOURCE 初始化失败。
 */
uint32_t idx = 0;
 KEEP_SYMBOL system_adapt_status_t system_adapt_init(void)
{

    LED_status_t         ret1  = LED_OK;
    HANDLER_LED_status_t ret2  = HANDLER_LED_OK;
    system_adapt_status_t ret3 = ADAPT_OK;

	  /* 实例化 LED 底层驱动，并绑定 LED 操作、OS 延时和系统时基接口。 */
    ret1 = led_driver_inst(
              &led_driver1,
              &led_test_operation,
              &os_test,
              &get_time_base_test);

    if(LED_OK!=ret1)
    {
        
#ifdef DEBUG
        DEBUG_OUT("led driver inst false");
#endif
        ret3 = ADAPT_ERRORRESOURCE;
        return ret3;
    }
    else
    {

#ifdef DEBUG
        DEBUG_OUT("led driver inst successful");
#endif

    }


    /* 实例化 LED handler，并绑定队列、任务、临界区、延时及时基接口。 */
    ret2 = led_handler_inst(&test_handler,
              &led_handler_os_delay,
              &led_handler_os_queue,
              &led_handler_os_critical,
              &led_handler_os_task,
              &led_handler_get_time_base
              );
    if(HANDLER_LED_OK!=ret2)
    {
        
#ifdef DEBUG
        DEBUG_OUT("led handler inst false");
#endif
        ret3 = ADAPT_ERRORRESOURCE;
        return ret3;
    }
    else
    {

#ifdef DEBUG
        DEBUG_OUT("led handler inst successful at system_adapt_init");
#endif

    }

		test_handler.pf_led_mount(&led_driver1,
                              &test_handler,
                                          &idx);

    return ret3;
}


/**
 * @brief 根据 Flash 中保存的 LED 静态配置创建运行时资源。
 *
 * 从 Flash 读取 LED handler 配置，创建运行时队列和 LED handler 任务，
 * 随后创建温湿度 handler 任务。任务句柄和队列句柄保存在 RAM 中。
 */
void System_Adaptation_runtime_init(void)
{
    /* 1. 获取 Flash 中的静态配置 */

    bsp_led_handler_t *p_test_handler =
        (bsp_led_handler_t *)FLASH_LED_HANDLER_ADDR;

    bsp_led_drive_t *p_led_driver1 =
        (bsp_led_drive_t *)FLASH_LED_DRIVE_ADDR;


    /* 2. 创建 Queue，获取新的 RAM 句柄 */
    if(HANDLER_LED_OK !=p_test_handler-> \
            p_os_queue->\
            pf_os_queue_create(10,
                               sizeof(uint32_t),
                               &handler_runtime.queue_handler))
    {

#ifdef DEBUG
    DEBUG_OUT("queue create is false");
#endif
       return ;
    }   

    QueueHandle_t test_queue = xQueueCreate(1,sizeof(humi_temp_event_t*));
    even_queue = test_queue;

    


    /* 3. 创建 Task，获取新的 RAM 句柄 */

    if(HANDLER_LED_OK !=p_test_handler-> \
            p_os_task->\
            pf_os_task_create(handler_led_task_code,
                            "handler led task code",
                                                521,
                                                p_test_handler,
                                                  0,
                                &handler_runtime.task_handler))

    {

#ifdef DEBUG
    DEBUG_OUT("task create is false");
#endif
       /*创建任务失败,之前创建的队列要一同删除*/
       p_test_handler->p_os_queue->\
           pf_os_queue_delete(handler_runtime.queue_handler);
       return ;
    }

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
    /* 4. 初始化运行时状态 */

    /* 5. 将静态配置和运行时状态关联起来 */
}


/**
 * @brief 创建温湿度事件队列并启动温湿度 handler 任务。
 *
 * 此入口仅启动温湿度处理流程，不创建 LED handler 的运行时资源。
 */
void System_Adaptation_runtime_init2(void)
{
    /* 1. 获取 Flash 中的静态配置 */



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
    /* 4. 初始化运行时状态 */

    /* 5. 将静态配置和运行时状态关联起来 */
}


/**
 * @brief 使用 Flash 中的 LED handler 配置执行一次 LED 控制操作。
 *
 * handler 的静态配置从 Flash 映射地址读取，运行时状态使用 RAM 中的
 * handler_runtime。
 */
void Test1(void)
{

    bsp_led_handler_t *p_test_handler =
        (bsp_led_handler_t *)FLASH_LED_HANDLER_ADDR;

    bsp_led_drive_t *p_led_driver1 =
        (bsp_led_drive_t *)FLASH_LED_DRIVE_ADDR;

//		p_test_handler->pf_led_mount(p_led_driver1,
//                              p_test_handler,
//                                          &idx);

    p_test_handler->pf_led_control(p_test_handler,
                             &handler_runtime,
                                          1000,
                                               10,
                         PROPORTON_1_1,
                                    idx);

    /*
    uint32_t idx = 0;
    uint32_t idx2 = 0;
      
    test_handler.pf_led_mount(&led_driver1,
                              &test_handler,
                                          &idx);


    test_handler.pf_led_control(&test_handler,
                                    1000,
                                          10,
                   PROPORTON_1_1,
                               idx2);
    */

}




/**
 * @brief 向温湿度事件队列发送事件指针。
 *
 * 队列元素类型为 humi_temp_event_t *，发送时复制的是事件指针，
 * 并非将整个事件结构体复制进队列。
 */
void Test2(void)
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
}

//******************************Application Code******************************//

