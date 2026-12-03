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
 *
 *TODO:need ai to write Comments
 * @file bsp_sht3x_driver.h
 * @brief 
 *TODO:need ai to write Comments
 * @author Noser
 * @version 1.0
 * @date 2026-12-03
 */
#ifndef __BSP_SHT3X_DRIVER_H__
#define __BSP_SHT3X_DRIVER_H__


//********************************Includes***********************************//
#include <stdint.h>
#include <stddef.h>


#include "SEGGER_RTT.h"
//********************************Includes***********************************//


//*********************************Defines***********************************//
#define OS_SUPPROT                                           /* 启用 OS 接口 */

#define DEBUG                                                /* 启用调试日志 */


#define SHT3X_INIT_YES 1                                         /* 已初始化 */
#define SHT3X_INIT_NO  0                                         /* 未初始化 */

/* 通过 SEGGER RTT 输出调试字符串 */
#define DEBUG_OUT(X) SEGGER_RTT_printf(0,"%s\r\n",X)

//*********************************Defines***********************************//

//*********************************Declaring***********************************//

typedef enum
{
    SHT3X_OK               = 0,        /* Operation completed successfully.  */
    SHT3X_ERROR            = 1,        /* Run-time error without case matched*/
    SHT3X_ERRORTIMEOUT     = 2,        /* Operation failed with timeout     */
    SHT3X_ERRORRESOURCE    = 3,        /* Resource not available.           */
    SHT3X_ERRORPARAMETER   = 4,        /* Parameter error.                  */
    SHT3X_ERRORNOMEMORY    = 5,        /* Out of memory.                    */
    SHT3X_ERRORISR         = 6,        /* Not allowed in ISR context        */
    SHT3X_RESERVED         = 0x7FFFFFFF /* Reserved                          */
}sht3x_status_t;

#ifndef HARDWARE_IIC
typedef struct {
    sht3x_status_t (*pf_iic_init)               (void);
    sht3x_status_t (*pf_iic_deinit)             (void);
    sht3x_status_t (*pf_iic_start)              (void);
    sht3x_status_t (*pf_iic_stop)               (void);
    sht3x_status_t (*pf_iic_wait_ack)           (void);
    sht3x_status_t (*pf_iic_sent_ack)           (void);
    sht3x_status_t (*pf_iic_sent_no_ack)        (void);
    sht3x_status_t (*pf_iic_read_byte)(uint8_t    addr,
                                       uint8_t  *pdata,
                                       uint8_t   size);

    sht3x_status_t (*pf_iic_write_byte)(uint8_t   addr,
                                        uint8_t    cmd,
                                         uint8_t  size,
                                       uint8_t *pdata);

    sht3x_status_t (*pf_critical_enter)         (void);
    sht3x_status_t (*pf_critical_exti)          (void);

}sht3x_iic_driver_interface_t;
#endif

#ifdef HARDWARE_IIC
typedef struct {
    sht3x_status_t (*pf_iic_init)               (void);
    sht3x_status_t (*pf_iic_deinit)             (void);
    sht3x_status_t (*pf_iic_sent_ack)           (void);
    sht3x_status_t (*pf_iic_sent_no_ack)        (void);
    sht3x_status_t (*pf_iic_read_byte)(uint8_t    addr,
                                       uint8_t  *pdata,
                                       uint8_t   size);

    sht3x_status_t (*pf_iic_write_byte)(uint8_t   addr,
                                        uint8_t *pdata,
                                        uint8_t  size);

}sht3x_iic_driver_interface_t;

#endif

typedef struct {

    /*TODO:need ai to write Comments*/
    sht3x_status_t(*pf_get_time_base)(uint32_t* const);

}sht3x_get_time_base_t;


#ifdef OS_SUPPROT
typedef struct {

    /*TODO:need ai to write Comments*/
    sht3x_status_t(*pf_os_delay)(uint32_t const);

}sht3x_os_delay_ms_t;

#endif

typedef struct sht3x_humi_and_temp {
    float humi;
    float temp;
}sht3x_humi_and_temp_t;

typedef struct bsp_sht3x_driver {

    uint8_t                   is_iic_driver_init;         /* 标记是否初始化过*/
    sht3x_humi_and_temp_t    *humi_and_temp_data;
    //1.需要由driver外部提供的接口
    /*MCU core*/

    sht3x_get_time_base_t   *p_get_time_base;/*TODO:need ai to write Comments*/

    sht3x_iic_driver_interface_t* p_iic_port;/*TODO:need ai to write Comments*/

    /*os api*/
#ifdef OS_SUPPROT

    sht3x_os_delay_ms_t     *pf_os_delay_ms; /*TODO:need ai to write Comments*/

#endif

    //2.提供给外部的接口,需要通过driverr对象调用
    sht3x_status_t (*pf_init)               (void *self);          /* 初始化 */
    sht3x_status_t (*pf_deinit)             (void *self);        /* 反初始化 */
    sht3x_status_t (*pf_check_status)       (void *self);        /* 检查状态 */
    sht3x_status_t (*pf_read_id)       (void *self);             /* 检查状态 */

    /* 读湿度 读温度 */
    sht3x_status_t (*pf_read_hum_and_temp)  (void *const self);

    sht3x_status_t (*pf_hibernating)        (void *self);           /* 休眠 */
    sht3x_status_t (*pf_wakeup)             (void *self);           /* 唤醒 */
    
}bsp_sht3x_driver_t;

typedef struct {

//1.需要由driver外部提供的接口
    /*MCU core*/

    sht3x_get_time_base_t   *p_get_time_base;/*TODO:need ai to write Comments*/

    sht3x_iic_driver_interface_t* p_iic_port;/*TODO:need ai to write Comments*/

    /*os api*/
#ifdef OS_SUPPROT

    sht3x_os_delay_ms_t     *pf_os_delay_ms; /*TODO:need ai to write Comments*/

#endif

}sht3x_need_arg_t;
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
sht3x_status_t bsp_sht3x_driver_inst(bsp_sht3x_driver_t   *const          self,
                                   sht3x_need_arg_t     *const sht3x_need_arg);

//*********************************Declaring***********************************//




#endif /* end of include guard: __BSP_SHT3X_DRIVER_H__ */
