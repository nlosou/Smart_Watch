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
 *  @par dependencies
 * stdint.h
 * stddef.h
 *
 * @file Bsp_humi_handler.h
 * @brief 
 * @author Noser
 * @version 1.3
 * @date 2026-11-28
 */

//********************************Includes***********************************//

#include <stdint.h>
#include <stddef.h>

#include "SEGGER_RTT.h"
//********************************Includes***********************************//


//*********************************Defines***********************************//

#define OS_SUPPROT                                 /* 启用 OS 适配接口 */
#define DEBUG                                      /* 启用调试日志 */

/* 通过 SEGGER RTT 输出调试字符串 */
#define DEBUG_OUT(X) SEGGER_RTT_printf(0,"%s\r\n",X)

#define INIT_HANDLER_HUMI_TEMP_YES 1                     /* 已初始化 */
#define INIT_HANDLER_HUMI_TEMP_NO  0                     /* 未初始化 */

#define SENSOR_AVAILABLE            1/*TODO:need ai to write Annotation*/

#define SENSOR_UNAVAILABLE          0/*TODO:need ai to write Annotation*/


#define INIT_PATERN 0xA5A5A5A5                     /* 初始化模式标记 */
#define MAX_HUMI_TEMP_NUM          10
/* 通过 SEGGER RTT 输出调试字符串 */
#define DEBUG_OUT(X) SEGGER_RTT_printf(0,"%s\r\n",X)


//*********************************Defines***********************************//


//*********************************Declaring*********************************//
typedef enum
{
    HANDLER_HUMI_TEMP_OK               = 0,        /* Operation completed successfully.  */
    HANDLER_HUMI_TEMP_ERROR            = 1,        /* Run-time error without case matched*/
    HANDLER_HUMI_TEMP_ERRORTIMEOUT     = 2,        /* Operation failed with timeout     */
    HANDLER_HUMI_TEMP_ERRORRESOURCE    = 3,        /* Resource not available.           */
    HANDLER_HUMI_TEMP_ERRORPARAMETER   = 4,        /* Parameter error.                  */
    HANDLER_HUMI_TEMP_ERRORNOMEMORY    = 5,        /* Out of memory.                    */
    HANDLER_HUMI_TEMP_ERRORISR         = 6,        /* Not allowed in ISR context        */
    HANDLER_HUMI_TEMP_RESERVED         = 0x7FFFFFFF /* Reserved                          */
}handler_humi_temp_status_t;


typedef enum
{
    AHT21_DRIVER_TYPE  = 0,//TODO:need ai to write Annotation
 
    DH21_DRIVER_TYPE   = 1,//TODO:need ai to write Annotation
    SHT3X__DRIVER_TYPE = 2,//TODO:need ai to write Annotation
    xxxx_DRIVER_TYPE   = 0xFF//此处可以增加其他类型的温湿度传感器

}handler_humi_driver_type;

typedef enum
{
    ONLY_TEMP     = 0,
    ONLY_HUMI     = 1,
    TEMP_AND_HUMI = 3
}humi_temp_event_type_t;

typedef struct humi_temp_event {
    float                       humi;
    float                       temp;
    uint32_t               life_time;
    uint32_t               last_time;
    humi_temp_event_type_t evet_type;
    void           (*callback)(void*argument);
}humi_temp_event_t;


#ifdef OS_SUPPROT
typedef struct {

    /**
     * @brief 
     * TODO:need ai to write Annotation
     * @param TODO:need ai to write Annotation
     * @param task_name
     *TODO:need ai to write Annotation
     * @param task_stack_size
     *TODO:need ai to write Annotation
     * @param parameters
     *TODO:need ai to write Annotation
     * @param priority
     *TODO:need ai to write Annotation
     * @param task_handler
     *TODO:need ai to write Annotation
     */
    handler_humi_temp_status_t (*pf_os_task_create)(void * const task_code,
                                              const char * const task_name,
                                              uint32_t     task_stack_size,
                                          void     * const      parameters,
                                          uint32_t                priority,
                                          void    ** const   task_handler);

    /**
     * @brief 
     *TODO:need ai to write Annotation
     * @param 
     *TODO:need ai to write Annotation
     */
    handler_humi_temp_status_t(*pf_os_task_delete)(void * const task_handler);

    /**
     * @brief 
     *TODO:need ai to write Annotation
     * @param 
     *TODO:need ai to write Annotation
     */
    handler_humi_temp_status_t(*pf_os_task_delete_self)(void);



}bsp_humi_temp_task_handler_t;

typedef struct {
    /**
     * @brief 创建消息队列。
     * @param queue_lenth 队列长度。
     * @param queue_item_size 单个队列元素大小。
     * @param queue_handler 输出队列句柄。
     */
    handler_humi_temp_status_t (*pf_os_queue_create)(
                         const uint32_t  queue_lenth,
                      const uint32_t queue_item_size,
                    void ** const     queue_handler);

    /**
     * @brief 删除消息队列。
     * @param queue_handler 待删除的队列句柄。
     */
    handler_humi_temp_status_t (*pf_os_queue_delete)(void*const queue_handler);

    /**
     * @brief 向队列发送数据。
     * @param queue_handler 队列句柄。
     * @param iteme 待发送数据指针。
     * @param time_out 等待超时时间。
     */
    handler_humi_temp_status_t (*pf_os_queue_sent)(
                     void *    const queue_handler,
                     void *    const         iteme,
                     uint32_t            time_out);

    /**
     * @brief 从队列接收数据。
     * @param queue_handler 队列句柄。
     * @param iteme 接收数据指针。
     * @param time_out 等待超时时间。
     */
    handler_humi_temp_status_t (*pf_os_queue_recevie)(
                           void * const queue_handler,
                           void * const         iteme,
                           uint32_t         time_out);


}bsp_humi_temp_queue_handler_t;

typedef struct {

    /* OS 延时接口 */
     handler_humi_temp_status_t (*pf_os_delay_ms)(const uint32_t);

}bsp_humi_temp_delay_handler_t;

typedef struct {

    /* 进入临界区 */
    handler_humi_temp_status_t  (*pf_os_critical_enter)(void);

    /* 退出临界区 */
    handler_humi_temp_status_t   (*pf_os_critical_exti)(void);

}bsp_humi_temp_critical_handler_t;


#endif


typedef struct {
    handler_humi_temp_status_t  (*pf_get_tick)(uint32_t *const);
}bsp_humi_temp_handler_get_tick_t;


typedef struct {
    uint8_t               is_sensor_available;/*TODO:need ai to write Annotation*/

    handler_humi_driver_type   drive_type_num;/*TODO:need ai to write Annotation*/

    void                *humi_and_temp_driver;/*TODO:need ai to write Annotation*/

}humi_temp_driver_info;

typedef struct {
    uint32_t                                humi_temp_driver_index;
    humi_temp_driver_info *humi_and_temp_driver[MAX_HUMI_TEMP_NUM];
}humi_temp_driver_t;

typedef struct {

//1.1 Core需要提供的接口
    bsp_humi_temp_handler_get_tick_t *p_get_tick;

#ifdef OS_SUPPROT
    //1.2 OS需要提供的接口
    bsp_humi_temp_task_handler_t          *p_os_task;
    bsp_humi_temp_queue_handler_t        *p_os_queue;
    bsp_humi_temp_delay_handler_t        *p_os_delay;
    bsp_humi_temp_critical_handler_t  *p_os_critical;
#endif


}humi_temp_handler_need_arg_t;

typedef struct {

    uint8_t is_bsp_humi_temp_handler_init;/*TODO:need ai to write Annotation*/

    humi_temp_driver_t  humi_temp_driver_arry;

 	void*                           queue_handler;

    void*                           task_handler;
   
    //1.内部需要的外部提供的接口
    //1.1 Core需要提供的接口
    bsp_humi_temp_handler_get_tick_t *p_get_tick;

#ifdef OS_SUPPROT
    //1.2 OS需要提供的接口
    bsp_humi_temp_task_handler_t          *p_os_task;
    bsp_humi_temp_queue_handler_t        *p_os_queue;
    bsp_humi_temp_delay_handler_t        *p_os_delay;
    bsp_humi_temp_critical_handler_t  *p_os_critical;
#endif

    //2.提供给外部的接口(需要在.c文件里实现)
    //handler_humi_temp_status_t      (*pf_get_humi)(void*self,float*const);
    //handler_humi_temp_status_t      (*pf_get_temp)(void*self,float*const);
    handler_humi_temp_status_t (*pf_get_humi_temp)(void*self,
                    humi_temp_event_t *event);

}bsp_humi_temp_handler_t;


/**
 * @brief 
 *TODO:need ai to write Annotation
 * @param self
 *TODO:need ai to write Annotation
 * @param os_task
 *TODO:need ai to write Annotation
 * @param os_queue
 *TODO:need ai to write Annotation
 * @param os_critical
 *TODO:need ai to write Annotation
 * @param os_delay
 *TODO:need ai to write Annotation
 * @param get_tick
 *TODO:need ai to write Annotation
 *
 * @return 
 *TODO:need ai to write Annotation
 */
handler_humi_temp_status_t
handler_humi_temp_inst (void * const                   self,
                        humi_temp_handler_need_arg_t * input_need_arg);

/**
 * @brief 
 *
 *TODO:need ai to write Annotation
 * @param self
 *TODO:need ai to write Annotation
 * @param need_mount_driver
 *TODO:need ai to write Annotation
 *
 * @return 
 *TODO:need ai to write Annotation
 */
handler_humi_temp_status_t muont_humi_temp_driver_to_hanlder(
                                            void *const self,
                               void *const need_mount_driver,
                                       uint32_t* mount_index,
                    handler_humi_driver_type driver_type_num);

/**
 * @brief 
 *TODO:need ai to write Annotation
 * @param argument
 *TODO:need ai to write Annotation
 */
void humi_tmep_handler_thread(void *argument);

/**
 * @brief 
 *
 *TODO:need ai to write Annotation
 * @param self
 *
 *TODO:need ai to write Annotation
 * @return 
 *TODO:need ai to write Annotation
 */
handler_humi_temp_status_t humi_temp_deinit(void *const self);


//*********************************Declaring*********************************//
