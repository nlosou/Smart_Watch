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
 *
 * @file bsp_aht21_driver.h
 * -stdint.h
 * -stddef.h
 * -SEGGER_RTT.h(option)
 *
 * @brief 
 *TODO:need ai to write Comments
 * @author Noser
 * @version 1.0
 * @date 2026-11-25
 */

#ifndef __BSP_AHT21_DRIVER_H__
#define __BSP_AHT21_DRIVER_H__

//********************************Includes***********************************//
#include <stdint.h>
#include <stddef.h>


#include "SEGGER_RTT.h"
//********************************Includes***********************************//


//*********************************Defines***********************************//

#define OS_SUPPROT                                           /* 启用 OS 接口 */

#define DEBUG                                                /* 启用调试日志 */


#define AHT21_INIT_YES 1                                         /* 已初始化 */
#define AHT21_INIT_NO  0                                         /* 未初始化 */

/* 通过 SEGGER RTT 输出调试字符串 */
#define DEBUG_OUT(X) SEGGER_RTT_printf(0,"%s\r\n",X)

//*********************************Defines***********************************//

//*********************************Declaring***********************************//

typedef enum
{
    AHT21_OK               = 0,        /* Operation completed successfully.  */
    AHT21_ERROR            = 1,        /* Run-time error without case matched*/
    AHT21_ERRORTIMEOUT     = 2,        /* Operation failed with timeout     */
    AHT21_ERRORRESOURCE    = 3,        /* Resource not available.           */
    AHT21_ERRORPARAMETER   = 4,        /* Parameter error.                  */
    AHT21_ERRORNOMEMORY    = 5,        /* Out of memory.                    */
    AHT21_ERRORISR         = 6,        /* Not allowed in ISR context        */
    AHT21_RESERVED         = 0x7FFFFFFF /* Reserved                          */
}aht21_status_t;

#ifndef HARDWARE_IIC
typedef struct {
    aht21_status_t (*pf_iic_init)               (void);
    aht21_status_t (*pf_iic_deinit)             (void);
    aht21_status_t (*pf_iic_start)              (void);
    aht21_status_t (*pf_iic_stop)               (void);
    aht21_status_t (*pf_iic_wait_ack)           (void);
    aht21_status_t (*pf_iic_sent_ack)           (void);
    aht21_status_t (*pf_iic_sent_no_ack)        (void);
    aht21_status_t (*pf_iic_read_byte)(uint8_t    addr,
                                       uint8_t  *pdata,
                                       uint8_t   size);

    aht21_status_t (*pf_iic_write_byte)(uint8_t   addr,
                                        uint8_t    cmd,
                                         uint8_t  size,
                                       uint8_t *pdata);

    aht21_status_t (*pf_critical_enter)         (void);
    aht21_status_t (*pf_critical_exti)          (void);

}aht21_iic_driver_interface_t;
#endif

#ifdef HARDWARE_IIC
typedef struct {
    aht21_status_t (*pf_iic_init)               (void);
    aht21_status_t (*pf_iic_deinit)             (void);
    aht21_status_t (*pf_iic_sent_ack)           (void);
    aht21_status_t (*pf_iic_sent_no_ack)        (void);
    aht21_status_t (*pf_iic_read_byte)(uint8_t    addr,
                                       uint8_t  *pdata,
                                       uint8_t   size);

    aht21_status_t (*pf_iic_write_byte)(uint8_t   addr,
                                        uint8_t *pdata,
                                        uint8_t  size);

}aht21_iic_driver_interface_t;

#endif

typedef struct {

    /*TODO:need ai to write Comments*/
    aht21_status_t(*pf_get_time_base)(uint32_t* const);

}aht21_get_time_base_t;


#ifdef OS_SUPPROT
typedef struct {

    /*TODO:need ai to write Comments*/
    aht21_status_t(*pf_os_delay)(uint32_t const);

}aht21_os_delay_ms_t;

#endif

typedef struct humi_and_temp {
    float humi;
    float temp;
}humi_and_temp_t;

typedef struct bsp_aht21_driver {

    uint8_t                   is_iic_driver_init;         /* 标记是否初始化过*/
    humi_and_temp_t           *humi_and_temp_data;
    //1.需要由driver外部提供的接口
    /*MCU core*/

    aht21_get_time_base_t   *p_get_time_base;/*TODO:need ai to write Comments*/

    aht21_iic_driver_interface_t* p_iic_port;/*TODO:need ai to write Comments*/

    /*os api*/
#ifdef OS_SUPPROT

    aht21_os_delay_ms_t     *pf_os_delay_ms; /*TODO:need ai to write Comments*/

#endif

    //2.提供给外部的接口,需要通过driverr对象调用
    aht21_status_t (*pf_init)               (void *self);          /* 初始化 */
    aht21_status_t (*pf_deinit)             (void *self);        /* 反初始化 */
    aht21_status_t (*pf_check_status)       (void *self);        /* 检查状态 */
    aht21_status_t (*pf_read_id)       (void *self);        /* 检查状态 */

    /* 读湿度 读温度 */
    aht21_status_t (*pf_read_hum_and_temp)  (void *const self);

    aht21_status_t (*pf_hibernating)        (void *self);           /* 休眠 */
    aht21_status_t (*pf_wakeup)             (void *self);           /* 唤醒 */
    
}bsp_aht21_driver_t;

typedef struct {

//1.需要由driver外部提供的接口
    /*MCU core*/

    aht21_get_time_base_t   *p_get_time_base;/*TODO:need ai to write Comments*/

    aht21_iic_driver_interface_t* p_iic_port;/*TODO:need ai to write Comments*/

    /*os api*/
#ifdef OS_SUPPROT

    aht21_os_delay_ms_t     *pf_os_delay_ms; /*TODO:need ai to write Comments*/

#endif

}aht21_need_arg_t;
/**
 * @brief TODO:need ai to write Comments
 *
 * @param self
 *TODO:need ai to write Comments
 * @param ath21_ops
 *TODO:need ai to write Comments
 * @param get_time_base
 *TODO:need ai to write Comments
 * @param #endif
 *TODO:need ai to write Comments
 *
 * @return 
 *TODO:need ai to write Comments
 */
aht21_status_t bsp_aht21_driver_inst(bsp_aht21_driver_t   *const          self,
                                   aht21_need_arg_t     *const aht21_need_arg);

//*********************************Declaring***********************************//


#endif /* end of include guard: __BSP_AHT21_DRIVER_H__ */


