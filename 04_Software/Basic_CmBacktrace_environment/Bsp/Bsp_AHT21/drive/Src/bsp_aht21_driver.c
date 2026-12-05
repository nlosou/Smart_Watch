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
 *
 * @par dependencies
 * -bsp_aht21_driver.h
 *
 * @file bsp_aht21_driver.c
 * @brief AHT21 温湿度传感器驱动实现。
 * 实现设备初始化、状态读取、温湿度读取及反初始化流程。
 * @author Noser
 * @version 1.1
 * @date 2026-11-26
 */

//********************************Includes***********************************//

#include "bsp_aht21_driver.h"

//********************************Includes***********************************//


//*********************************Defines***********************************//
#define AHT21_ADDR                          (0x38)
#define AHT21_WRITE                            (0)
#define AHT21_READ                             (1)

#define AHT21_HUMI_SCALE    (0.000095367431640625f)
#define AHT21_TEMP_SCALE    (0.00019073486328125f)

#define POWER_ON_DELAY_TIME                  (100)
#define WAIT_TIME_AFTER_MEASUREMENT           (80)
//*********************************Defines***********************************//

static aht21_status_t aht21_init(void *self)
{
    aht21_status_t ret = AHT21_OK;
    bsp_aht21_driver_t* aht21_driver = NULL;
    //1.判断指针是否为空
    if(NULL == self)
    {
#ifdef DEBUG
        DEBUG_OUT("aht21_init arg is null");
#endif
        ret = AHT21_ERRORPARAMETER;
        return ret;
    }
    union {
        void *p_void;
        bsp_aht21_driver_t *p_aht21;
    } ptr_cast;
    
    ptr_cast.p_void = self;
    aht21_driver = ptr_cast.p_aht21;
    //2.判断aht21是否初始化过
    if(AHT21_INIT_NO == aht21_driver->is_iic_driver_init)
    {

#ifdef DEBUG
        DEBUG_OUT("AHT21 has already been initialized.");
#endif
        ret =AHT21_ERRORRESOURCE;
        return ret;
    }
    
    if ((NULL == aht21_driver->pf_check_status) ||
    (NULL == aht21_driver->p_get_time_base) ||
    (NULL == aht21_driver->p_iic_port)       ||
    (NULL == aht21_driver->pf_deinit))
    {
        // 注意：如果项目有日志系统，这里建议加上 DEBUG_OUT 打印是哪个指针为空，方便排查
#ifdef DEBUG
        DEBUG_OUT("aht21_get_data error: driver ops incomplete.");
#endif
        ret = AHT21_ERROR; // 视你的错误码宏定义而定
        return ret;
    }   
    //3.检测aht21是否稳定下来,通过get_time_base来获取当前是否是上电后超100ms
    uint32_t tick_time = 0;
    if(AHT21_OK != aht21_driver->p_get_time_base->pf_get_time_base(&tick_time))
    {
#ifdef DEBUG
        DEBUG_OUT("aht21_get_time_base is error");
#endif
        ret =AHT21_ERRORRESOURCE;
        return ret;
    }
    if(tick_time < 100)
    {

#ifdef DEBUG
        DEBUG_OUT("The time since the AHT21 was powered\
                          on has not exceeded 100 ms.");
#endif
        aht21_driver->pf_os_delay_ms->pf_os_delay(POWER_ON_DELAY_TIME);
    }
    //4.读取状态字,与0x18与后不等于0x18,就初始化0x18,0x1C,0x1e
    uint8_t test_data = 0;
    if(AHT21_OK!=aht21_driver->p_iic_port->pf_iic_read_byte
        (AHT21_ADDR << 1 | AHT21_READ,&test_data,sizeof(test_data)))
    {

#ifdef DEBUG
        DEBUG_OUT("aht21 read statuc is false");
#endif
        ret =AHT21_ERRORRESOURCE;
        return ret;
 
    }
    if(0x18!=(test_data & 0x18))
    {
#ifdef DEBUG
        DEBUG_OUT("The result of (status word & 0x18) is not equal to 0x18.");
#endif
    //4.1 TODO: 初始化0x18,0x1C,0x1e寄存器
        ret =AHT21_ERRORRESOURCE;
        return ret;
 
    }

    //4.2 初始化成功了
    
#ifdef DEBUG
        DEBUG_OUT("aht21 init is SUCCESS!!!");
#endif
 
    return ret;
}

static aht21_status_t aht21_deinit(void *self)
{
    aht21_status_t ret               = AHT21_OK;
    bsp_aht21_driver_t* aht21_driver = NULL;
    //1.判断指针是否为空
    
    if(NULL == self)
    {
#ifdef DEBUG
        DEBUG_OUT("aht21_deinit arg is null");
#endif
        ret = AHT21_ERRORPARAMETER;
        return ret;
    }
    union {
        void *p_void;
        bsp_aht21_driver_t *p_aht21;
    } ptr_cast;
    
    ptr_cast.p_void = self;
    aht21_driver = ptr_cast.p_aht21;    //2.判断aht21是否初始化过
    if(AHT21_INIT_NO == aht21_driver->is_iic_driver_init)
    {

#ifdef DEBUG
        DEBUG_OUT("AHT21 is no initialized.");
#endif
        ret =AHT21_ERRORRESOURCE;
        return ret;
    }
    
    //3.将self内部成员置为NULL
    *aht21_driver = (bsp_aht21_driver_t){0};

    aht21_driver->is_iic_driver_init = AHT21_INIT_NO;
    

#ifdef DEBUG
        DEBUG_OUT("aht21 deinit is SUCCESS!!!");
#endif
 
  return ret;
}

static aht21_status_t aht21_check_status(void *self)
{
    aht21_status_t ret = AHT21_OK; 
    bsp_aht21_driver_t* aht21_driver = NULL;
    
    // 1. 判断通用指针是否为空
    if(NULL == self)
    {
#ifdef DEBUG
        DEBUG_OUT("aht21_read arg is null");
#endif
        ret = AHT21_ERRORPARAMETER;
        return ret;
    }

    // 【修复点1：使用 union 进行安全的类型双关，消除 CERT C EXP39-C 告警】
    union {
        void *p_void;
        bsp_aht21_driver_t *p_aht21;
    } ptr_cast;
    
    ptr_cast.p_void = self;
    aht21_driver = ptr_cast.p_aht21;

    // 2. 判断 aht21 是否初始化过
    if(AHT21_INIT_NO == aht21_driver->is_iic_driver_init)
    {
#ifdef DEBUG
        DEBUG_OUT("AHT21 is no initialized.");
#endif
        ret = AHT21_ERRORRESOURCE;
        return ret;
    }
    
    // 【修复点2：必须先判断 p_iic_port 实体指针是否为空！】
    if(NULL == aht21_driver->p_iic_port)
    {
#ifdef DEBUG
        DEBUG_OUT("aht21 p_iic_port is null");
#endif
        ret = AHT21_ERRORPARAMETER;
        return ret;
    }

    // 3. 判断函数指针是否为空
    if(NULL == aht21_driver->p_iic_port->pf_iic_read_byte)
    {
#ifdef DEBUG
        DEBUG_OUT("aht21 pf_iic_read_byte is null");
#endif
        ret = AHT21_ERRORPARAMETER;
        return ret;
    }

    // 4. 读取状态字
    uint8_t test_data = 0;
    if(AHT21_OK != aht21_driver->p_iic_port->pf_iic_read_byte(
        (uint8_t)(AHT21_ADDR << 1 | AHT21_READ), &test_data, sizeof(test_data)))
    {
#ifdef DEBUG
        DEBUG_OUT("aht21 read status is false");
#endif
        ret = AHT21_ERRORRESOURCE;
        return ret;
    }

    // 5. 检查测量是否完成
    if(((test_data >> 7) & 0x01) != 0)
    {
#ifdef DEBUG
        DEBUG_OUT("The measurement has not been completed.");
#endif
        ret = AHT21_ERRORRESOURCE;
        return ret;
    }

#ifdef DEBUG
    DEBUG_OUT("The measurement has been completed.");
#endif
    
    return ret;
}

static aht21_status_t aht21_read_id(void *self)
{

    aht21_status_t ret = AHT21_OK; 
    bsp_aht21_driver_t* aht21_driver = NULL;
    //1.判断指针是否为空
    if(NULL == self)
    {
#ifdef DEBUG
        DEBUG_OUT("aht21_read arg is null");
#endif
        ret = AHT21_ERRORPARAMETER;
        return ret;
    }
    union {
        void *p_void;
        bsp_aht21_driver_t *p_aht21;
    } ptr_cast;
    
    ptr_cast.p_void = self;
    aht21_driver = ptr_cast.p_aht21;
   //2.判断aht21是否初始化过
    if(AHT21_INIT_NO == aht21_driver->is_iic_driver_init)
    {

#ifdef DEBUG
        DEBUG_OUT("AHT21 is no initialized.");
#endif
        ret =AHT21_ERRORRESOURCE;
        return ret;
    }
    
    //3,读取状态字
    uint8_t test_data = 0;

    if(NULL == aht21_driver->p_iic_port->pf_iic_read_byte)
    {

#ifdef DEBUG
        DEBUG_OUT("aht21_read arg is null");
#endif
        ret = AHT21_ERRORPARAMETER;
        return ret;
 
    }
    if(AHT21_OK!=aht21_driver->p_iic_port->pf_iic_read_byte
        (AHT21_ADDR << 1 | AHT21_READ,&test_data,sizeof(test_data)))
    {

#ifdef DEBUG
        DEBUG_OUT("aht21 read statuc is false");
#endif
        ret =AHT21_ERRORRESOURCE;
        return ret;
    }
#ifdef DEBUG
        DEBUG_OUT("aht21 read statis is successfully");
#endif
        
    return ret;
}
static aht21_status_t aht21_read_humi_and_temp(void * const self)
{
    aht21_status_t ret = AHT21_OK; 
    bsp_aht21_driver_t* aht21_driver = NULL;
    //1.判断指针是否为空
    if(NULL == self)
    {
#ifdef DEBUG
        DEBUG_OUT("aht21_read arg is null");
#endif
        ret = AHT21_ERRORPARAMETER;
        return ret;
    }

    union {
        void *p_void;
        bsp_aht21_driver_t * const p_aht21;
    } ptr_cast;
    
    ptr_cast.p_void = self;
    aht21_driver = ptr_cast.p_aht21;
   //2.判断aht21是否初始化过
    if(AHT21_INIT_NO == aht21_driver->is_iic_driver_init)
    {

#ifdef DEBUG
        DEBUG_OUT("AHT21 is no initialized.");
#endif
        ret =AHT21_ERRORRESOURCE;
        return ret;
    }
    //3,延迟10ms
#ifdef OS_SUPPROT
    if(NULL == aht21_driver->pf_os_delay_ms->pf_os_delay)
    {

#ifdef DEBUG
        DEBUG_OUT("aht21_read arg is null");
#endif
        ret = AHT21_ERRORPARAMETER;
        return ret;
 
    }
    aht21_driver->pf_os_delay_ms->pf_os_delay(10);
#endif
    //4.发送0xAC测量命令,并延迟80ms
    uint8_t aht21_arg[2] = {0x33,0x00};
    aht21_driver->p_iic_port->pf_iic_write_byte((AHT21_ADDR),0xAC,2,aht21_arg);

 #ifdef OS_SUPPROT
    aht21_driver->pf_os_delay_ms->pf_os_delay(WAIT_TIME_AFTER_MEASUREMENT);
#endif
    
    //5.读取状态字,判断是否是否测量完成
    uint8_t get_data[10] = {0};
    //5.1测量成功就连续接收六个字节
    aht21_driver->p_iic_port->pf_iic_read_byte((AHT21_ADDR << 1)|AHT21_READ,get_data,6);

    if(((get_data[0]>> 7) & 0x01) != 0)
    {
    //5.2 TODO:否则继续等待
#ifdef DEBUG
        DEBUG_OUT("The measurement has not been completed.");
#endif
        ret =AHT21_ERRORRESOURCE;
        return ret;
    }
    else
    {

#ifdef DEBUG
        DEBUG_OUT("The measurement is completed.!!!");
#endif
 
    }
    //6.1 TODO 接收完6个字节后,发送ACK,接受crc

    //6.2接收完6个字节后,发送NACK,结束
    aht21_driver->p_iic_port->pf_iic_sent_no_ack();

#ifndef HARDWARE_IIC
    aht21_driver->p_iic_port->pf_critical_enter();
#endif 
    //7,往返回值里填入数据
    const uint32_t raw_humi =
    ((uint32_t)get_data[1] << 12U) |
    ((uint32_t)get_data[2] << 4U) |
    ((uint32_t)get_data[3] >> 4U);

    const uint32_t raw_temp =
    ((uint32_t)(get_data[3] & 0x0FU) << 16U) |
    ((uint32_t)get_data[4] << 8U) |
    (uint32_t)get_data[5];

aht21_driver->humi_and_temp_data->humi =
    (float)raw_humi * AHT21_HUMI_SCALE;

aht21_driver->humi_and_temp_data->temp =
    (float)raw_temp * AHT21_TEMP_SCALE - 50.0f;
#ifndef HARDWARE_IIC
    aht21_driver->p_iic_port->pf_critical_exti();
#endif 
    return ret;
}

/*
static aht21_status_t aht21_soft_reset(void *self)
{

}
*/


#ifdef UNITY
#include "unity.h"
#endif

/**
 * @brief 实例化 AHT21 驱动对象。
 *
 * 校验输入参数,绑定外部接口与内部接口,并完成设备初始化。
 *
 * @param self           驱动对象。
 * @param aht21_need_arg 外部提供的接口集合。
 *
 * @return AHT21_OK 成功；其他状态码表示参数、资源或通信错误。
 */
aht21_status_t bsp_aht21_driver_inst(bsp_aht21_driver_t   *const        self,
                                    aht21_need_arg_t*   const aht21_need_arg)
{

#ifdef UNITY
UNITY_TEST_ASSERT_NOT_NULL(self,__LINE__,"paht21_instance is a null pointer");
UNITY_TEST_ASSERT_NOT_NULL(aht21_need_arg,__LINE__,"paht21_instance is a null pointer");
#endif
    aht21_status_t ret = AHT21_OK;
    //1.检测输入参数是否合法
    if(NULL == self||
       NULL == aht21_need_arg||
       NULL == aht21_need_arg->p_get_time_base||
       NULL ==aht21_need_arg->p_iic_port
#ifdef OS_SUPPROT
       || NULL ==aht21_need_arg->pf_os_delay_ms
#endif
            )
    {

#ifdef DEBUG
        DEBUG_OUT("bsp_aht21_driver_inst arg is null");
#endif
        ret = AHT21_ERRORPARAMETER;
        return ret;
    }

    //1.1 检测是否已经初始化过
    if(AHT21_INIT_YES == self->is_iic_driver_init)
    {

#ifdef DEBUG
        DEBUG_OUT("AHT21 has already been initialized.");
#endif
        ret = AHT21_ERRORRESOURCE;
        return ret;
    }

    //2.绑定由外部提供的接口
    self->p_get_time_base =aht21_need_arg->p_get_time_base;
    self->p_iic_port      =aht21_need_arg->p_iic_port;
#ifdef OS_SUPPROT
    self->pf_os_delay_ms  = aht21_need_arg->pf_os_delay_ms;
#endif 

        
    //3. 绑定提供给外部使用的接口（必须先构造对象）

    self->pf_init               = &aht21_init;
    self->pf_deinit             = &aht21_deinit;
    self->pf_check_status       = &aht21_check_status;
    self->pf_read_id            = &aht21_read_id;

    self->pf_read_hum_and_temp  = &aht21_read_humi_and_temp;

    //4.初始化
    self->p_iic_port->pf_iic_init();

    static humi_and_temp_t test_data = {0};
    self->humi_and_temp_data = &test_data;
    //5.设置已经初始化
    self->is_iic_driver_init = AHT21_INIT_YES;

#ifdef DEBUG
        DEBUG_OUT("AHT21 has is  initialized successfully");
#endif
 
    return ret;
}
