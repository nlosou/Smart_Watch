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
 * @par dependencies
 * - Bsp_humi_temp_handler.h
 * @file Bsp_humi_temp_handler.c
 * @brief 
 * @author Noser
 * @version 
 * @date 2026-11-28
 */


//********************************Includes***********************************//
#include "Bsp_humi_temp_handler.h"
#include "bsp_aht21_driver.h"
//********************************Includes***********************************//



//*********************************Defines***********************************//

//*********************************Implement***********************************//

static void humi_tmep_handler_thread(void *argument)
{
    bsp_humi_temp_handler_t* bsp_humi_temp_hanlder = \
        (bsp_humi_temp_handler_t*)argument;

    uint32_t need_control_driver = 0;    
    while(1)
    {
        //1.阻塞接收数据
        bsp_humi_temp_hanlder->p_os_queue->pf_os_queue_recevie(
                          bsp_humi_temp_hanlder->queue_handler,
                                          &need_control_driver,
                                                   0xFFFFFFFF);

        //2.强制转换
        if(AHT21_DRIVER_TYPE == bsp_humi_temp_hanlder->humi_temp_driver_arry.\
                    humi_and_temp_driver[need_control_driver]->drive_type_num)
        {

         bsp_aht21_driver_t* control_driver = (bsp_aht21_driver_t*)\
                        bsp_humi_temp_hanlder->humi_temp_driver_arry.\
         humi_and_temp_driver[need_control_driver]->humi_and_temp_driver;

         control_driver->pf_read_hum_and_temp(control_driver,
                         control_driver->humi_and_temp_data);

        }
        //else if(xxxx_DRIVER_TYPE == xxx)  //此处可以增加其他类型的温湿度传感器
        

    }
}

static handler_humi_temp_status_t init_humi_temp_data(void*self)
{
    
    handler_humi_temp_status_t ret;
    if(NULL == self)
    {
#ifdef DEBUG
        DEBUG_OUT("init humi temp data arg is null");
#endif
        ret = HANDLER_HUMI_TEMP_ERRORPARAMETER;
        return ret;
    }
    bsp_humi_temp_handler_t* bsp_humi_temp_handler = \
        (bsp_humi_temp_handler_t*)self;
 
    bsp_humi_temp_handler->humi_temp_driver_arry.humi_temp_driver_index = 0;
    static humi_temp_driver_info driver_pool[MAX_HUMI_TEMP_NUM];

    for (uint8_t i = 0; i < MAX_HUMI_TEMP_NUM; i++)
    {
        bsp_humi_temp_handler->humi_temp_driver_arry.
            humi_and_temp_driver[i] = &driver_pool[i];

        bsp_humi_temp_handler->humi_temp_driver_arry.
            humi_and_temp_driver[i]->humi_and_temp_driver = NULL;

        bsp_humi_temp_handler->humi_temp_driver_arry.
            humi_and_temp_driver[i]->drive_type_num = xxxx_DRIVER_TYPE;
    }
#ifdef DEBUG
        DEBUG_OUT("humi_tmep_data is init");
#endif

    return ret;
}


static handler_humi_temp_status_t get_humi_temp(void*self,
                        uint32_t goal_driver)
{

    handler_humi_temp_status_t ret;
    //1.检测输入参数
    if(NULL == self||xxxx_DRIVER_TYPE== goal_driver)
    {
#ifdef DEBUG
        DEBUG_OUT("get_humi_temp  arg is null");
#endif
        ret = HANDLER_HUMI_TEMP_ERRORPARAMETER;
        return ret;
    }

    handler_humi_driver_type need_control_driver = goal_driver;

    //2.通知
    bsp_humi_temp_handler_t* bsp_humi_temp_handler = \
        (bsp_humi_temp_handler_t*)self;
 
    if(HANDLER_HUMI_TEMP_OK != bsp_humi_temp_handler->p_os_queue->\
                             pf_os_queue_sent(bsp_humi_temp_handler
                          ->queue_handler,&need_control_driver,0) )
    {

#ifdef DEBUG
        DEBUG_OUT("queue sent fasle");
#endif
        ret =HANDLER_HUMI_TEMP_ERRORRESOURCE;
        return ret;
    }
    
#ifdef DEBUG
    DEBUG_OUT("queue sent successful");
#endif
 
    return ret;

}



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
handler_humi_temp_status_t handler_humi_temp_inst(void            *const self,
#ifdef OS_SUPPROT
                           bsp_humi_temp_task_handler_t        *const os_task,
                           bsp_humi_temp_queue_handler_t      *const os_queue,
                           bsp_humi_temp_critical_handler_t*const os_critical,
                           bsp_humi_temp_delay_handler_t      *const os_delay,
#endif
                             bsp_humi_temp_handler_get_tick_t *const get_tick)
{

    handler_humi_temp_status_t ret;
    //1.检测输入的参数是否为NULL
    if(NULL == self||
#ifdef OS_SUPPROT
       NULL == os_task||
       NULL == os_queue||
       NULL == os_critical||
       NULL == os_delay||
#endif
       NULL == get_tick
            )
    {

#ifdef DEBUG
        DEBUG_OUT("handler_humi_temp_init arg is null");
#endif
        ret = HANDLER_HUMI_TEMP_ERRORPARAMETER;
        return ret;
    }

    bsp_humi_temp_handler_t* bsp_humi_temp_hanlder = \
        (bsp_humi_temp_handler_t*)self;
    //2.判断handler是否已经初始化过
    if(INIT_HANDLER_HUMI_TEMP_YES == bsp_humi_temp_hanlder->\
                               is_bsp_humi_temp_handler_init)
    {

#ifdef DEBUG
        DEBUG_OUT("handler_humi_temp has been init");
#endif
        ret =HANDLER_HUMI_TEMP_ERRORRESOURCE;
        return ret;
 
    }
    // 3. 绑定 handler 内部实现需要的外部接口
    // 3.1 Core 提供的接口
    bsp_humi_temp_hanlder->p_get_tick = get_tick;

#ifdef OS_SUPPROT
    // 3.2 OS 提供的接口
    bsp_humi_temp_hanlder->p_os_task     =     os_task;
    bsp_humi_temp_hanlder->p_os_queue    =    os_queue;
    bsp_humi_temp_hanlder->p_os_delay    =    os_delay;
    bsp_humi_temp_hanlder->p_os_critical = os_critical;
#endif    
    // 4. 绑定 handler 提供给外部的接口

//    bsp_humi_temp_hanlder->pf_get_humi     =       pf_get_humi;
//    bsp_humi_temp_hanlder->pf_get_temp     =       pf_get_temp;
    bsp_humi_temp_hanlder->pf_get_humi_temp = get_humi_temp;    
    //5.初始化handler内部数据
    
    init_humi_temp_data(self);
#ifdef DEBUG
        DEBUG_OUT("handler_humi_temp is init successfully");
#endif
 
    //5.1创建任务
    if(HANDLER_HUMI_TEMP_OK !=bsp_humi_temp_hanlder-> \
                         p_os_task->pf_os_task_create(
                              humi_tmep_handler_thread,
                            "humi_tmep_handler_thread",
                                                   512,
                                                  self,
                                                     0,
                  &bsp_humi_temp_hanlder->task_handler))
    {

#ifdef DEBUG
        DEBUG_OUT("handler_humi_temp task created false");
#endif
        bsp_humi_temp_hanlder->p_os_task->pf_os_task_delete\
                      (bsp_humi_temp_hanlder->task_handler);
        ret =HANDLER_HUMI_TEMP_ERRORRESOURCE;
        return ret;
    }

    //5.1创建创建队列
    if(HANDLER_HUMI_TEMP_OK !=bsp_humi_temp_hanlder->\
    p_os_queue->pf_os_queue_create(1,sizeof(uint32_t),
               &bsp_humi_temp_hanlder->queue_handler))
    {
#ifdef DEBUG
        DEBUG_OUT("handler_humi_temp queue created false");
#endif
        bsp_humi_temp_hanlder->p_os_task->pf_os_task_delete\
                      (bsp_humi_temp_hanlder->task_handler);

        bsp_humi_temp_hanlder->p_os_queue->pf_os_queue_delete\
                      (bsp_humi_temp_hanlder->queue_handler);
        
        ret =HANDLER_HUMI_TEMP_ERRORRESOURCE;
        return ret;
    }
        bsp_humi_temp_hanlder->is_bsp_humi_temp_handler_init = \
                                     INIT_HANDLER_HUMI_TEMP_YES;
    return ret;
}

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
                    handler_humi_driver_type driver_type_num)                            
{
    handler_humi_temp_status_t ret;
    //1.检测输入的参数是否为NULL
    if(NULL == self||
       NULL == need_mount_driver
            )
    {

#ifdef DEBUG
        DEBUG_OUT("handler_humi_temp_init arg is null");
#endif
        ret = HANDLER_HUMI_TEMP_ERRORPARAMETER;
        return ret;
    }
    bsp_humi_temp_handler_t* bsp_humi_temp_handler = \
        (bsp_humi_temp_handler_t*)self;
 
    //2.检测handler是否已经初始化了
    if(INIT_HANDLER_HUMI_TEMP_YES != bsp_humi_temp_handler->\
                               is_bsp_humi_temp_handler_init)
    {

#ifdef DEBUG
        DEBUG_OUT("handler_humi_temp has been init");
#endif
        ret = HANDLER_HUMI_TEMP_ERRORRESOURCE;
        return ret;
    }

    //3,判断当前是否已经挂载满了
    if(MAX_HUMI_TEMP_NUM < bsp_humi_temp_handler->\
     humi_temp_driver_arry.humi_temp_driver_index)
    {
#ifdef DEBUG
        DEBUG_OUT("humi temp mount is full");
#endif
        ret = HANDLER_HUMI_TEMP_ERRORRESOURCE;
        return ret;
    }

    //4.进入临界区
#ifdef OS_SUPPROT
    bsp_humi_temp_handler->p_os_critical->pf_os_critical_enter();
#endif

    //4.1 绑定driver
    bsp_humi_temp_handler->humi_temp_driver_arry.\
     humi_and_temp_driver[bsp_humi_temp_handler->\
        humi_temp_driver_arry.humi_temp_driver_index]->\
        humi_and_temp_driver = need_mount_driver;

    //4.2 绑定driver 类似
    bsp_humi_temp_handler->humi_temp_driver_arry.\
        humi_and_temp_driver[bsp_humi_temp_handler->\
        humi_temp_driver_arry.humi_temp_driver_index]->\
        drive_type_num= driver_type_num;

    *mount_index = bsp_humi_temp_handler->\
    humi_temp_driver_arry.humi_temp_driver_index;

    bsp_humi_temp_handler->humi_temp_driver_arry.\
                          humi_temp_driver_index++;

    //5.退出临界区
#ifdef OS_SUPPROT
    bsp_humi_temp_handler->p_os_critical->pf_os_critical_exti();
#endif

#ifdef DEBUG
        DEBUG_OUT("humi temp mount is mount successfully");
#endif
    return ret;
}
//*********************************Implement***********************************//


