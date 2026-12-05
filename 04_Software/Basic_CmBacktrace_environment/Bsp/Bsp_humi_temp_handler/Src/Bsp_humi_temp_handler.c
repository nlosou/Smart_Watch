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
 * @version 1.3
 * @date 2026-11-28
 */


//********************************Includes***********************************//
#include "Bsp_humi_temp_handler.h"
#include "bsp_aht21_driver.h"
#include "bsp_sht3x_driver.h"
//********************************Includes***********************************//



//*********************************Defines***********************************//



//*********************************Defines***********************************//


//*********************************Private variables*************************//


//*********************************Private variables*************************//

//*********************************Defines***********************************//

//*********************************Implement*********************************//


static void
find_available_humi_temp_sensor (void * self, 
                                 void * driver,
                                 void * driver_need_arg,
                                 handler_humi_driver_type driver_type)
{
    //0 检测输入的参数
    if ((NULL == self) ||
        (NULL == driver) ||
        (NULL == driver_need_arg))
    {
#ifdef DEBUG
        DEBUG_OUT("find_available_humi_temp_sensor: invalid input parameter!\r\n");
#endif
        return;
    }

    static uint32_t index = 0;
    switch (driver_type)
    {
        case AHT21_DRIVER_TYPE:
            ;
           bsp_aht21_driver_t*  snesor_driver = (bsp_aht21_driver_t*)driver;
         // 1,先使用inst构造传感器driver
           if(AHT21_OK != bsp_aht21_driver_inst(snesor_driver,
                              (aht21_need_arg_t *) driver_need_arg))
           {
#ifdef DEBUG
            DEBUG_OUT("aht21 inst false !!!");
#endif
            return; 
           }
            // 2.并通过raedid,检测传感器是否存在
            if(AHT21_OK == snesor_driver->pf_read_id(driver))
            {

            // 3.存在就绑定到handler上
            muont_humi_temp_driver_to_hanlder(self,
                    driver,
                    &index,
                    driver_type);
            }

            break;
        case DH21_DRIVER_TYPE:
            break;
        case SHT3X__DRIVER_TYPE:
            ;
            bsp_sht3x_driver_t*  sht3x_driver = (bsp_sht3x_driver_t*)driver;
            // 1,先使用inst构造传感器driver
           if(SHT3X_OK != bsp_sht3x_driver_inst(sht3x_driver,
                              (sht3x_need_arg_t *) driver_need_arg))
           {
#ifdef DEBUG
            DEBUG_OUT("sht3x inst false !!!");
#endif
            return; 
           }
            // 2.并通过raedid,检测传感器是否存在
            if(SHT3X_OK== sht3x_driver->pf_read_id(driver))
            {

            // 3.存在就绑定到handler上
            muont_humi_temp_driver_to_hanlder(self,
                    driver,
                    &index,
                    driver_type);
            }
            break;
      //case xxxx_DRIVER_TYPE:TODO:此处可以增加其他传感器
        default:
#ifdef DEBUG
            DEBUG_OUT("find_available_humi_temp_sensor: unsupported driver type!\r\n");
#endif
            break;
    }

    return;
}

    
extern void* even_queue;


void humi_tmep_handler_thread(void *argument)
{
    uint32_t need_control_driver = 0;    

     humi_temp_event_t *get_event; 
    
    //0.1 一个handler管理多个传感器driver
    bsp_humi_temp_handler_t  humi_temp_handler = {0}; 

    //0.2 定义 aht21对象
    bsp_aht21_driver_t                   aht21_driver = {0};
   extern aht21_need_arg_t               aht21_need_arg; 

    //0.3 TODO:此处定义其他传感器对象
    bsp_sht3x_driver_t                   sht3x_driver = {0};
    extern sht3x_need_arg_t              sht3x_need_arg;

    humi_temp_handler_need_arg_t *handler_need_arg = 
            (humi_temp_handler_need_arg_t*)argument;

    if(NULL == handler_need_arg)
    {
        
    }
    //1.初始化humi_temp_handler
    handler_humi_temp_inst(&humi_temp_handler,
    (humi_temp_handler_need_arg_t*)argument);

    humi_temp_handler.queue_handler = even_queue;


    //3.检测是否有可用传感器
     
    //3.1 检测aht21是否可用
    
    find_available_humi_temp_sensor(&humi_temp_handler,
                                    &aht21_driver,
                                    &aht21_need_arg,
                                    AHT21_DRIVER_TYPE);


    // 3.2 TODO: 此处可以增加其他传感器
    find_available_humi_temp_sensor(&humi_temp_handler,
                                    &sht3x_driver,
                                    &sht3x_need_arg,
                                    SHT3X__DRIVER_TYPE);


    uint32_t current_tick                          = 0;
    void *available_driver                         = 0;
    uint8_t driver_unavailable_cnt                 = 0;
    handler_humi_driver_type available_driver_type = 0;
    while(1)
    {
        //1.阻塞接收数据
        humi_temp_handler.p_os_queue->pf_os_queue_recevie(
                                               even_queue,
                                               &get_event,
                                              0xFFFFFFFF);

        //2.从设备池里找出可用的传感器
find_available_driver:
        ;
        for(uint8_t i = 0 ; i < MAX_HUMI_TEMP_NUM ; i++)
        {
            
            //2.1有可用的设备就读取温湿度
            if(SENSOR_AVAILABLE == humi_temp_handler.\
            humi_temp_driver_arry.humi_and_temp_driver[i]->\
                                        is_sensor_available)
            {

                available_driver =humi_temp_handler.humi_temp_driver_arry.\
                             humi_and_temp_driver[i]->humi_and_temp_driver;

                available_driver_type = humi_temp_handler.\
                                    humi_temp_driver_arry.\
                   humi_and_temp_driver[i]->drive_type_num;

                //2.2 根据不同的设备类型,选择不同的温湿度读取函数
                switch(available_driver_type)
                {
                    case AHT21_DRIVER_TYPE:                
                        ;
                        humi_temp_handler.p_get_tick->
                           pf_get_tick(&current_tick);

                        driver_unavailable_cnt = 0;
                        if(current_tick - get_event->last_time > get_event->
                                       life_time|| 0 == get_event->last_time)
                        {
                            if(AHT21_OK == ((bsp_aht21_driver_t*)\
                                              available_driver)->\
                           pf_read_hum_and_temp(available_driver))
                            {
                                get_event->last_time = current_tick;
#ifdef DEBUG
                                DEBUG_OUT("aht21 get new temp and humi data");
#endif
                                get_event->humi =((bsp_aht21_driver_t*)\
                                                       available_driver)
                                             ->humi_and_temp_data->humi;

                                get_event->temp=((bsp_aht21_driver_t*)\
                                                     available_driver)\
                                            ->humi_and_temp_data->temp;
                            }
                            else
                            {
#ifdef DEBUG
                                DEBUG_OUT("temp and humi sensor is error");
#endif
                                //2.3 sensor错误,将当前的driver
                                //设置为SENSOR_UNAVAILABLE
                                 humi_temp_handler.\
                                 humi_temp_driver_arry.\
                                 humi_and_temp_driver[i]->\
                                 is_sensor_available = SENSOR_UNAVAILABLE;

                                 driver_unavailable_cnt = 0;
                                 ((bsp_aht21_driver_t*)available_driver)->\
                                               pf_deinit(available_driver);
                                //2.4 寻找其他可用driver
                                goto find_available_driver;
 
                            }



                        }
                        else
                        {
#ifdef DEBUG
                            DEBUG_OUT("The data is still fresh.");
#endif
                        }
                        
                        break;
                    case DH21_DRIVER_TYPE:
                        break;
                    case SHT3X__DRIVER_TYPE:
                        ;
                        humi_temp_handler.p_get_tick->pf_get_tick(&current_tick);

                        driver_unavailable_cnt = 0;
                        if(current_tick - get_event->last_time > get_event->\
                                       life_time|| 0 == get_event->last_time)
                        {
                            if(SHT3X_OK == ((bsp_sht3x_driver_t*)\
                                              available_driver)->\
                           pf_read_hum_and_temp(available_driver))
                            {
                                get_event->last_time = current_tick;
#ifdef DEBUG
                                DEBUG_OUT("sht3x get new temp and humi data");
#endif
                                get_event->humi =((bsp_sht3x_driver_t*)\
                                                      available_driver)\
                                             ->humi_and_temp_data->humi;

                                get_event->temp=((bsp_sht3x_driver_t*)
                          available_driver)->humi_and_temp_data->temp;

                            }
                            else
                            {
#ifdef DEBUG
                                DEBUG_OUT("temp and humi sensor is error");
#endif
                                //2.3 sensor错误,将当前的driver
                                //设置为SENSOR_UNAVAILABLE
                                 humi_temp_handler.\
                                 humi_temp_driver_arry.\
                                 humi_and_temp_driver[i]->\
                                 is_sensor_available = SENSOR_UNAVAILABLE;

                                 driver_unavailable_cnt = 0;
                                 ((bsp_sht3x_driver_t*)available_driver)->\
                                               pf_deinit(available_driver);
                                //2.4 寻找其他可用driver
                                goto find_available_driver;
 
                            }



                        }
                        else
                        {
#ifdef DEBUG
                            DEBUG_OUT("The data is still fresh.");
#endif
                        }
 
                        break;
                    case xxxx_DRIVER_TYPE:
                        break;
                    //TODO:此处可以增加其他传感器
                    default:
                        break;
                }
                get_event->callback(get_event);
                break;;

            }
            driver_unavailable_cnt++;

        }

        //3.1 如果设备池里所有设备都不可用就,释放task与queue
        if(MAX_HUMI_TEMP_NUM <= driver_unavailable_cnt)
        {

#ifdef DEBUG
            DEBUG_OUT("Delete the task and queue");
#endif
 

            humi_temp_deinit(&humi_temp_handler);
            //3.2 删除队列
            if(HANDLER_HUMI_TEMP_OK == humi_temp_handler.\
              p_os_queue->pf_os_queue_delete(even_queue))
            {

#ifdef DEBUG
            DEBUG_OUT("queue delete is successfully");
#endif
        
            }
            else
            {

#ifdef DEBUG
            DEBUG_OUT("queue delete is false");
#endif
            }

            //3.2 删除任务
            if(HANDLER_HUMI_TEMP_OK == humi_temp_handler.\
                       p_os_task->pf_os_task_delete_self()
                    )
            {

#ifdef DEBUG
            DEBUG_OUT("task delete is successfully");
#endif
 
            }
            else
            {
#ifdef DEBUG
            DEBUG_OUT("task delete is false");
#endif
            }
            
        }
        
    }
}




static handler_humi_temp_status_t init_humi_temp_data(void*self)
{
    
    handler_humi_temp_status_t ret = HANDLER_HUMI_TEMP_OK;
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

        bsp_humi_temp_handler->humi_temp_driver_arry.
            humi_and_temp_driver[i]->is_sensor_available = SENSOR_UNAVAILABLE;
 
    }
#ifdef DEBUG
        DEBUG_OUT("humi_tmep_data is init");
#endif

    return ret;
}


static handler_humi_temp_status_t get_humi_temp(void*self,
                        humi_temp_event_t *event)
{

    handler_humi_temp_status_t ret;
    //1.检测输入参数
    if(NULL == self||NULL == event)
    {
#ifdef DEBUG
        DEBUG_OUT("get_humi_temp  arg is null");
#endif
        ret = HANDLER_HUMI_TEMP_ERRORPARAMETER;
        return ret;
    }


    //2.通知
    bsp_humi_temp_handler_t* bsp_humi_temp_handler = \
        (bsp_humi_temp_handler_t*)self;
 
    if(HANDLER_HUMI_TEMP_OK != bsp_humi_temp_handler->p_os_queue->\
                             pf_os_queue_sent(bsp_humi_temp_handler
                          ->queue_handler,&event,0) )
    {

#ifdef DEBUG
        DEBUG_OUT("queue sent fasle");
#endif
        ret = HANDLER_HUMI_TEMP_ERRORRESOURCE;
        return ret;
    }
    
#ifdef DEBUG
    DEBUG_OUT("queue sent successful");
#endif
 
    return ret;

}



/**
 * @brief 初始化温湿度 handler 并绑定外部接口。
 *
 * @param self           温湿度 handler 对象。
 * @param input_need_arg 外部提供的接口集合。
 *
 * @return HANDLER_HUMI_TEMP_OK 成功；其他状态码表示参数或资源错误。
 */
handler_humi_temp_status_t handler_humi_temp_inst(void            *const self,
                                humi_temp_handler_need_arg_t * input_need_arg)
{

    handler_humi_temp_status_t ret = HANDLER_HUMI_TEMP_OK;
    //1.检测输入的参数是否为NULL
    if(NULL == self||
       NULL == input_need_arg||
#ifdef OS_SUPPROT
       NULL ==input_need_arg->p_os_task||
       NULL ==input_need_arg->p_os_queue||
       NULL ==input_need_arg->p_os_critical||
       NULL ==input_need_arg->p_os_delay||
#endif
       NULL ==input_need_arg->p_get_tick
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
    bsp_humi_temp_hanlder->p_get_tick =input_need_arg->p_get_tick;

#ifdef OS_SUPPROT
    // 3.2 OS 提供的接口
    bsp_humi_temp_hanlder->p_os_task     =    input_need_arg->p_os_task;
    bsp_humi_temp_hanlder->p_os_queue    =   input_need_arg->p_os_queue;
    bsp_humi_temp_hanlder->p_os_delay    =   input_need_arg->p_os_delay;
    bsp_humi_temp_hanlder->p_os_critical =input_need_arg->p_os_critical;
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
        bsp_humi_temp_hanlder->is_bsp_humi_temp_handler_init = \
                                     INIT_HANDLER_HUMI_TEMP_YES;
    return ret;
}

/**
 * @brief 将温湿度驱动挂载到 handler 的设备池。
 *
 * @param self              温湿度 handler 对象。
 * @param need_mount_driver 待挂载的驱动对象。
 * @param mount_index       输出挂载下标。
 * @param driver_type_num   驱动类型编号。
 *
 * @return HANDLER_HUMI_TEMP_OK 成功；其他状态码表示参数或资源错误。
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
    if(MAX_HUMI_TEMP_NUM <= bsp_humi_temp_handler->\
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

    //4.1 挂载driver对象
    bsp_humi_temp_handler->humi_temp_driver_arry.\
     humi_and_temp_driver[bsp_humi_temp_handler->\
        humi_temp_driver_arry.humi_temp_driver_index]->\
        humi_and_temp_driver = need_mount_driver;

    //4.2 添加driver的类型
    bsp_humi_temp_handler->humi_temp_driver_arry.\
        humi_and_temp_driver[bsp_humi_temp_handler->\
        humi_temp_driver_arry.humi_temp_driver_index]->\
        drive_type_num = driver_type_num;
    //4.3 置为可用
    bsp_humi_temp_handler->humi_temp_driver_arry.\
        humi_and_temp_driver[bsp_humi_temp_handler->\
        humi_temp_driver_arry.humi_temp_driver_index]->\
        is_sensor_available = SENSOR_AVAILABLE;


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

handler_humi_temp_status_t humi_temp_deinit(void *const self)
{
    bsp_humi_temp_handler_t* humi_temp_handler = (bsp_humi_temp_handler_t*)\
        self;

    humi_temp_handler->is_bsp_humi_temp_handler_init = INIT_HANDLER_HUMI_TEMP_NO;

   return HANDLER_HUMI_TEMP_OK;
}
//*********************************Implement***********************************//
