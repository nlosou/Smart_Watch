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
 * -bsp_sht3x_driver.h
 *
 * @file bsp_sht3x_driver.c
 * @brief SHT3x 温湿度传感器驱动实现。
 * 基于 SHT3x-DIS 数据手册实现单次测量、状态读取、CRC 校验及
 * 休眠/唤醒流程，并兼容 OS 与裸机两种运行环境。
 * @author Noser
 * @version 1.0
 * @date 2026-12-03
 */

//********************************Includes***********************************//

#include "bsp_sht3x_driver.h"

//********************************Includes***********************************//


//*********************************Defines***********************************//
#define SHT3X_ADDR                          (0x44U)  /* ADDR 接地时的7位地址*/
#define SHT3X_READ                          (1U)     /* IIC 读方向位 */

/* SHT3x 16位命令字(MSB先发) */
#define SHT3X_CMD_SINGLE_SHOT_HIGH          (0x2400U)/* 高重复性单次测量 */
#define SHT3X_CMD_READ_STATUS               (0xF32DU)/* 读状态寄存器 */
#define SHT3X_CMD_SOFT_RESET                (0x30A2U)/* 软复位 */
#define SHT3X_CMD_BREAK                     (0x3093U)/* 停止周期测量 */

#define SHT3X_BYTE_MASK                     (0xFFU)  /* 单字节掩码 */
#define SHT3X_BYTE_SHIFT                    (8U)     /* 高字节移位 */

/* 测量数据中温度、湿度原始值的起始下标 */
#define SHT3X_TEMP_DATA_INDEX               (0U)
#define SHT3X_HUMI_DATA_INDEX               (3U)
#define SHT3X_DATA_WORD_SIZE                (2U)     /* 每个数据字2字节 */

#define SHT3X_STATUS_DATA_SIZE              (3U)     /* 状态字+CRC */
#define SHT3X_MEASURE_DATA_SIZE             (6U)     /* 温度2+CRC+湿度2+CRC */

/* CRC-8 参数:多项式0x31,初值0xFF,不反射,无最终异或 */
#define SHT3X_CRC_POLYNOMIAL                (0x31U)
#define SHT3X_CRC_INIT_VALUE                (0xFFU)
#define SHT3X_CRC_BIT_MASK                  (0x80U)
#define SHT3X_CRC_BITS                      (8U)

/* 状态寄存器中的错误标志 */
#define SHT3X_STATUS_CMD_FAILED             (1U << 1U)
#define SHT3X_STATUS_WRITE_CRC_FAILED       (1U << 0U)

/* 数据手册规定的关键延时(ms) */
#define SHT3X_POWER_UP_DELAY_MS             (2U)     /* 上电至空闲最大1.5ms */
#define SHT3X_RESET_DELAY_MS                (2U)     /* 软复位最大1.5ms */
#define SHT3X_MEASUREMENT_DELAY_MS          (16U)    /* 高重复性最大15.5ms */
#define SHT3X_COMMAND_DELAY_MS              (1U)     /* 命令间最小等待1ms */

/* 原始数据到物理量的换算参数 */
#define SHT3X_RAW_DATA_MAX                  (65535.0f)
#define SHT3X_TEMP_SCALE                    (175.0f)
#define SHT3X_TEMP_OFFSET                   (-45.0f)
#define SHT3X_HUMI_SCALE                    (100.0f)
//*********************************Defines***********************************//


//**************************Internal helper functions*************************//
/**
 * @brief 计算 SHT3x 使用的 CRC-8 校验值。
 *
 * @param data   待校验数据的首地址。
 * @param length 待校验数据的字节数。
 * @return 计算得到的 CRC 值。
 */
static uint8_t sht3x_crc8(const uint8_t *const data, uint8_t length)
{
    uint8_t crc         = SHT3X_CRC_INIT_VALUE;
    uint8_t byte_index  = 0U;
    uint8_t bit_index   = 0U;

    if (NULL == data)
    {
        return crc;
    }

    for (byte_index = 0U; byte_index < length; byte_index++)
    {
        crc ^= data[byte_index];

        for (bit_index = 0U; bit_index < SHT3X_CRC_BITS; bit_index++)
        {
            if (0U != (crc & SHT3X_CRC_BIT_MASK))
            {
                crc = (uint8_t)((crc << 1U) ^ SHT3X_CRC_POLYNOMIAL);
            }
            else
            {
                crc = (uint8_t)(crc << 1U);
            }
        }
    }

    return crc;
}


/**
 * @brief 检查 IIC 接口集合中的函数指针是否均已绑定。
 *
 * @param iic_port IIC 接口集合。
 * @return SHT3X_OK 接口完整；SHT3X_ERRORPARAMETER 存在空指针。
 */
static sht3x_status_t
sht3x_iic_port_valid(const sht3x_iic_driver_interface_t *const iic_port)
{
    if ((NULL == iic_port)                              ||
        (NULL == iic_port->pf_iic_init)                 ||
        (NULL == iic_port->pf_iic_deinit)               ||
        (NULL == iic_port->pf_iic_read_byte)            ||
        (NULL == iic_port->pf_iic_write_byte)
#ifndef HARDWARE_IIC
        || (NULL == iic_port->pf_critical_enter)        ||
        (NULL == iic_port->pf_critical_exti)
#endif
       )
    {
        return SHT3X_ERRORPARAMETER;
    }

    return SHT3X_OK;
}


/**
 * @brief 按运行环境执行毫秒级延时。
 *
 * OS 环境下调用外部传入的 OS 延时接口；裸机环境下使用外部传入的
 * 时基接口轮询等待。
 *
 * @param driver   驱动对象。
 * @param delay_ms 延时时间(ms)。
 * @return SHT3X_OK 成功；其他状态码表示参数或时基接口错误。
 */
static sht3x_status_t sht3x_delay_ms(bsp_sht3x_driver_t *const driver,
                                     uint32_t                   delay_ms)
{
    sht3x_status_t ret = SHT3X_OK;

    if (NULL == driver)
    {
        ret = SHT3X_ERRORPARAMETER;
        return ret;
    }

#ifdef OS_SUPPROT
    if ((NULL == driver->pf_os_delay_ms) ||
        (NULL == driver->pf_os_delay_ms->pf_os_delay))
    {
        ret = SHT3X_ERRORPARAMETER;
        return ret;
    }

    ret = driver->pf_os_delay_ms->pf_os_delay(delay_ms);
#else
    uint32_t start_tick = 0U;
    uint32_t now_tick   = 0U;

    if ((NULL == driver->p_get_time_base) ||
        (NULL == driver->p_get_time_base->pf_get_time_base))
    {
        ret = SHT3X_ERRORPARAMETER;
        return ret;
    }

    ret = driver->p_get_time_base->pf_get_time_base(&start_tick);
    if (SHT3X_OK != ret)
    {
        return ret;
    }

    now_tick = start_tick;
    while ((now_tick - start_tick) < delay_ms)
    {
        ret = driver->p_get_time_base->pf_get_time_base(&now_tick);
        if (SHT3X_OK != ret)
        {
            return ret;
        }
    }
#endif

    return ret;
}


/**
 * @brief 释放 IIC 资源。
 *
 * @param driver 驱动对象。
 */
static void sht3x_release_iic(bsp_sht3x_driver_t *const driver)
{
    if ((NULL != driver)                                &&
        (NULL != driver->p_iic_port)                    &&
        (NULL != driver->p_iic_port->pf_iic_deinit))
    {
        (void)driver->p_iic_port->pf_iic_deinit();
    }
}


/**
 * @brief 向 SHT3x 发送一个 16 位命令。
 *
 * 软件 IIC 接口通过 cmd 参数与单字节数据组合发送 16 位命令；
 * 硬件 IIC 接口则直接发送两字节命令缓冲区。
 *
 * @param driver  驱动对象。
 * @param command 16 位命令字。
 * @return 底层 IIC 接口返回的状态码。
 */
static sht3x_status_t sht3x_send_command(bsp_sht3x_driver_t *const driver,
                                         uint16_t                    command)
{
#ifndef HARDWARE_IIC
    uint8_t command_lsb = (uint8_t)(command & SHT3X_BYTE_MASK);
#else
    uint8_t command_buffer[SHT3X_DATA_WORD_SIZE] = {0U, 0U};
#endif

    if ((NULL == driver) || (NULL == driver->p_iic_port))
    {
        return SHT3X_ERRORPARAMETER;
    }

#ifndef HARDWARE_IIC
    if (NULL == driver->p_iic_port->pf_iic_write_byte)
    {
        return SHT3X_ERRORPARAMETER;
    }

    return driver->p_iic_port->pf_iic_write_byte(
               SHT3X_ADDR,
               (uint8_t)(command >> SHT3X_BYTE_SHIFT),
               1U,
               &command_lsb);
#else
    if (NULL == driver->p_iic_port->pf_iic_write_byte)
    {
        return SHT3X_ERRORPARAMETER;
    }

    command_buffer[0] = (uint8_t)(command >> SHT3X_BYTE_SHIFT);
    command_buffer[1] = (uint8_t)(command & SHT3X_BYTE_MASK);

    return driver->p_iic_port->pf_iic_write_byte(SHT3X_ADDR,
                                                 command_buffer,
                                                 SHT3X_DATA_WORD_SIZE);
#endif
}


/**
 * @brief 从 SHT3x 读取指定长度的数据。
 *
 * @param driver 驱动对象。
 * @param buffer 接收缓冲区。
 * @param size   待读取的字节数。
 * @return 底层 IIC 接口返回的状态码。
 */
static sht3x_status_t sht3x_read_bytes(bsp_sht3x_driver_t *const driver,
                                       uint8_t *const             buffer,
                                       uint8_t                      size)
{
#ifndef HARDWARE_IIC
    uint8_t read_address = (uint8_t)((SHT3X_ADDR << 1U) | SHT3X_READ);
#endif

    if ((NULL == driver)                                ||
        (NULL == driver->p_iic_port)                    ||
        (NULL == buffer)                                ||
        (0U == size))
    {
        return SHT3X_ERRORPARAMETER;
    }

#ifndef HARDWARE_IIC
    if (NULL == driver->p_iic_port->pf_iic_read_byte)
    {
        return SHT3X_ERRORPARAMETER;
    }

    return driver->p_iic_port->pf_iic_read_byte(read_address, buffer, size);
#else
    if (NULL == driver->p_iic_port->pf_iic_read_byte)
    {
        return SHT3X_ERRORPARAMETER;
    }

    return driver->p_iic_port->pf_iic_read_byte(SHT3X_ADDR, buffer, size);
#endif
}


/**
 * @brief 读取并校验 SHT3x 状态寄存器。
 *
 * @param driver 驱动对象。
 * @param status 输出的 16 位状态字。
 * @return SHT3X_OK 成功；SHT3X_ERROR CRC 校验失败；其他为通信错误。
 */
static sht3x_status_t
sht3x_read_status_register(bsp_sht3x_driver_t *const driver,
                           uint16_t           *const status)
{
    sht3x_status_t ret = SHT3X_OK;
    uint8_t        buffer[SHT3X_STATUS_DATA_SIZE] = {0U};

    if ((NULL == driver) || (NULL == status))
    {
        ret = SHT3X_ERRORPARAMETER;
        return ret;
    }

    //1. 发送读状态寄存器命令
    ret = sht3x_send_command(driver, SHT3X_CMD_READ_STATUS);
    if (SHT3X_OK != ret)
    {
#ifdef DEBUG
        DEBUG_OUT("sht3x read status: send command failed");
#endif
        return ret;
    }

    //2. 等待命令处理完成
    ret = sht3x_delay_ms(driver, SHT3X_COMMAND_DELAY_MS);
    if (SHT3X_OK != ret)
    {
        return ret;
    }

    //3. 读取状态字与 CRC
    ret = sht3x_read_bytes(driver, buffer, SHT3X_STATUS_DATA_SIZE);
    if (SHT3X_OK != ret)
    {
#ifdef DEBUG
        DEBUG_OUT("sht3x read status: read data failed");
#endif
        return ret;
    }

    //4. 校验 CRC
    if (sht3x_crc8(buffer, SHT3X_DATA_WORD_SIZE) !=
        buffer[SHT3X_DATA_WORD_SIZE])
    {
#ifdef DEBUG
        DEBUG_OUT("sht3x read status: crc check failed");
#endif
        ret = SHT3X_ERROR;
        return ret;
    }

    //5. 组合状态字
    *status = (uint16_t)(((uint16_t)buffer[0] << SHT3X_BYTE_SHIFT) |
                         (uint16_t)buffer[1]);

    return ret;
}


/**
 * @brief 执行一次单次测量并校验温度、湿度原始数据。
 *
 * @param driver   驱动对象。
 * @param raw_temp 输出的温度原始值。
 * @param raw_humi 输出的湿度原始值。
 * @return SHT3X_OK 成功；SHT3X_ERROR CRC 校验失败；其他为通信错误。
 */
static sht3x_status_t
sht3x_read_measurement(bsp_sht3x_driver_t *const driver,
                       uint16_t           *const raw_temp,
                       uint16_t           *const raw_humi)
{
    sht3x_status_t ret = SHT3X_OK;
    uint8_t        buffer[SHT3X_MEASURE_DATA_SIZE] = {0U};

    if ((NULL == driver) || (NULL == raw_temp) || (NULL == raw_humi))
    {
        ret = SHT3X_ERRORPARAMETER;
        return ret;
    }

    //1. 发送高重复性单次测量命令(时钟拉伸关闭)
    ret = sht3x_send_command(driver, SHT3X_CMD_SINGLE_SHOT_HIGH);
    if (SHT3X_OK != ret)
    {
#ifdef DEBUG
        DEBUG_OUT("sht3x measure: send command failed");
#endif
        return ret;
    }

    //2. 等待测量完成
    ret = sht3x_delay_ms(driver, SHT3X_MEASUREMENT_DELAY_MS);
    if (SHT3X_OK != ret)
    {
        return ret;
    }

    //3. 读取温度、湿度及两个 CRC 字节
    ret = sht3x_read_bytes(driver, buffer, SHT3X_MEASURE_DATA_SIZE);
    if (SHT3X_OK != ret)
    {
#ifdef DEBUG
        DEBUG_OUT("sht3x measure: read data failed");
#endif
        return ret;
    }

    //4. 分别校验温度字和湿度字的 CRC
    if ((sht3x_crc8(&buffer[SHT3X_TEMP_DATA_INDEX],
                    SHT3X_DATA_WORD_SIZE) !=
         buffer[SHT3X_TEMP_DATA_INDEX + SHT3X_DATA_WORD_SIZE]) ||
        (sht3x_crc8(&buffer[SHT3X_HUMI_DATA_INDEX],
                    SHT3X_DATA_WORD_SIZE) !=
         buffer[SHT3X_HUMI_DATA_INDEX + SHT3X_DATA_WORD_SIZE]))
    {
#ifdef DEBUG
        DEBUG_OUT("sht3x measure: crc check failed");
#endif
        ret = SHT3X_ERROR;
        return ret;
    }

    //5. 组合温度、湿度原始值
    *raw_temp = (uint16_t)(((uint16_t)buffer[SHT3X_TEMP_DATA_INDEX] <<
                            SHT3X_BYTE_SHIFT) |
                           (uint16_t)buffer[SHT3X_TEMP_DATA_INDEX + 1U]);
    *raw_humi = (uint16_t)(((uint16_t)buffer[SHT3X_HUMI_DATA_INDEX] <<
                            SHT3X_BYTE_SHIFT) |
                           (uint16_t)buffer[SHT3X_HUMI_DATA_INDEX + 1U]);

    return ret;
}
//**************************Internal helper functions*************************//


//***********************Interfaces implemented internally********************//
/**
 * @brief 初始化 SHT3x 设备。
 *
 * @param self 驱动对象。
 * @return SHT3X_OK 成功；其他状态码表示参数、资源或通信错误。
 */
static sht3x_status_t sht3x_init(void *self)
{
    sht3x_status_t ret    = SHT3X_OK;
    uint16_t       status = 0U;

    //1. 检查输入参数
    if (NULL == self)
    {
#ifdef DEBUG
        DEBUG_OUT("sht3x_init arg is null");
#endif
        ret = SHT3X_ERRORPARAMETER;
        return ret;
    }

    bsp_sht3x_driver_t *driver = (bsp_sht3x_driver_t *)self;

    //2. 检查驱动是否已经初始化
    if (SHT3X_INIT_YES == driver->is_iic_driver_init)
    {
#ifdef DEBUG
        DEBUG_OUT("sht3x_init: driver already initialized");
#endif
        ret = SHT3X_ERRORRESOURCE;
        return ret;
    }

    //3. 检查外部接口是否已经绑定
    if ((NULL == driver->p_iic_port)                        ||
        (NULL == driver->p_get_time_base)                   ||
        (NULL == driver->p_get_time_base->pf_get_time_base)
#ifdef OS_SUPPROT
        || (NULL == driver->pf_os_delay_ms)                 ||
        (NULL == driver->pf_os_delay_ms->pf_os_delay)
#endif
       )
    {
#ifdef DEBUG
        DEBUG_OUT("sht3x_init: external interface is null");
#endif
        ret = SHT3X_ERRORPARAMETER;
        return ret;
    }

    if (SHT3X_OK != sht3x_iic_port_valid(driver->p_iic_port))
    {
#ifdef DEBUG
        DEBUG_OUT("sht3x_init: iic port invalid");
#endif
        ret = SHT3X_ERRORPARAMETER;
        return ret;
    }

    //4. 初始化 IIC 外设
    ret = driver->p_iic_port->pf_iic_init();
    if (SHT3X_OK != ret)
    {
#ifdef DEBUG
        DEBUG_OUT("sht3x_init: iic init failed");
#endif
        return ret;
    }

    //5. 等待传感器上电稳定
    ret = sht3x_delay_ms(driver, SHT3X_POWER_UP_DELAY_MS);
    if (SHT3X_OK != ret)
    {
        sht3x_release_iic(driver);
        return ret;
    }

    //6. 发送软复位命令,使传感器进入确定状态
    ret = sht3x_send_command(driver, SHT3X_CMD_SOFT_RESET);
    if (SHT3X_OK != ret)
    {
#ifdef DEBUG
        DEBUG_OUT("sht3x_init: soft reset failed");
#endif
        sht3x_release_iic(driver);
        return ret;
    }

    //7. 等待软复位完成
    ret = sht3x_delay_ms(driver, SHT3X_RESET_DELAY_MS);
    if (SHT3X_OK != ret)
    {
        sht3x_release_iic(driver);
        return ret;
    }

    //8. 读取状态寄存器,确认通信与 CRC 正常
    ret = sht3x_read_status_register(driver, &status);
    if (SHT3X_OK != ret)
    {
#ifdef DEBUG
        DEBUG_OUT("sht3x_init: read status register failed");
#endif
        sht3x_release_iic(driver);
        return ret;
    }

    if (0U != (status & (SHT3X_STATUS_CMD_FAILED |
                         SHT3X_STATUS_WRITE_CRC_FAILED)))
    {
#ifdef DEBUG
        DEBUG_OUT("sht3x_init: status register reports an error");
#endif
        sht3x_release_iic(driver);
        ret = SHT3X_ERRORRESOURCE;
        return ret;
    }

    //9. 更新驱动状态
    driver->is_iic_driver_init = SHT3X_INIT_YES;

#ifdef DEBUG
    DEBUG_OUT("sht3x init is SUCCESS!!!");
#endif

    return ret;
}


/**
 * @brief 反初始化 SHT3x 设备。
 *
 * @param self 驱动对象。
 * @return SHT3X_OK 成功；其他状态码表示参数或资源错误。
 */
static sht3x_status_t sht3x_deinit(void *self)
{
    sht3x_status_t ret = SHT3X_OK;

    //1. 检查输入参数
    if (NULL == self)
    {
#ifdef DEBUG
        DEBUG_OUT("sht3x_deinit arg is null");
#endif
        ret = SHT3X_ERRORPARAMETER;
        return ret;
    }

    bsp_sht3x_driver_t *driver = (bsp_sht3x_driver_t *)self;

    //2. 检查驱动是否已经初始化
    if (SHT3X_INIT_NO == driver->is_iic_driver_init)
    {
#ifdef DEBUG
        DEBUG_OUT("sht3x_deinit: driver not initialized");
#endif
        ret = SHT3X_ERRORRESOURCE;
        return ret;
    }

    //3. 反初始化 IIC 外设
    if ((NULL != driver->p_iic_port) &&
        (NULL != driver->p_iic_port->pf_iic_deinit))
    {
        ret = driver->p_iic_port->pf_iic_deinit();
    }
    else
    {
        ret = SHT3X_ERRORPARAMETER;
    }

    //4. 清除对象内部状态,避免残留已绑定接口
    driver->is_iic_driver_init   = SHT3X_INIT_NO;
    driver->humi_and_temp_data   = NULL;
    driver->p_get_time_base      = NULL;
    driver->p_iic_port           = NULL;
#ifdef OS_SUPPROT
    driver->pf_os_delay_ms       = NULL;
#endif
    driver->pf_init              = NULL;
    driver->pf_deinit            = NULL;
    driver->pf_check_status      = NULL;
    driver->pf_read_id           = NULL;
    driver->pf_read_hum_and_temp = NULL;
    driver->pf_hibernating       = NULL;
    driver->pf_wakeup            = NULL;

#ifdef DEBUG
    DEBUG_OUT("sht3x deinit is SUCCESS!!!");
#endif

    return ret;
}


/**
 * @brief 检查 SHT3x 状态寄存器是否报告错误。
 *
 * @param self 驱动对象。
 * @return SHT3X_OK 状态正常；其他状态码表示未初始化或设备异常。
 */
static sht3x_status_t sht3x_check_status(void *self)
{
    sht3x_status_t ret    = SHT3X_OK;
    uint16_t       status = 0U;

    //1. 检查输入参数
    if (NULL == self)
    {
#ifdef DEBUG
        DEBUG_OUT("sht3x_check_status arg is null");
#endif
        ret = SHT3X_ERRORPARAMETER;
        return ret;
    }

    bsp_sht3x_driver_t *driver = (bsp_sht3x_driver_t *)self;

    //2. 检查驱动是否已经初始化
    if (SHT3X_INIT_NO == driver->is_iic_driver_init)
    {
#ifdef DEBUG
        DEBUG_OUT("sht3x_check_status: driver not initialized");
#endif
        ret = SHT3X_ERRORRESOURCE;
        return ret;
    }

    //3. 检查 IIC 接口是否有效
    if (SHT3X_OK != sht3x_iic_port_valid(driver->p_iic_port))
    {
#ifdef DEBUG
        DEBUG_OUT("sht3x_check_status: iic port invalid");
#endif
        ret = SHT3X_ERRORPARAMETER;
        return ret;
    }

    //4. 读取状态寄存器
    ret = sht3x_read_status_register(driver, &status);
    if (SHT3X_OK != ret)
    {
#ifdef DEBUG
        DEBUG_OUT("sht3x_check_status: read status failed");
#endif
        return ret;
    }

    //5. 检查最近一次命令与写入数据的校验结果
    if (0U != (status & SHT3X_STATUS_CMD_FAILED))
    {
#ifdef DEBUG
        DEBUG_OUT("sht3x_check_status: last command failed");
#endif
        ret = SHT3X_ERRORRESOURCE;
        return ret;
    }

    if (0U != (status & SHT3X_STATUS_WRITE_CRC_FAILED))
    {
#ifdef DEBUG
        DEBUG_OUT("sht3x_check_status: last write crc failed");
#endif
        ret = SHT3X_ERRORRESOURCE;
        return ret;
    }

#ifdef DEBUG
    DEBUG_OUT("sht3x status is OK");
#endif

    return ret;
}


/**
 * @brief 读取设备标识信息。
 *
 * 通过读取状态寄存器并校验 CRC 来判断传感器是否正常应答。
 *
 * @param self 驱动对象。
 * @return SHT3X_OK 设备应答正常；其他状态码表示通信或校验失败。
 */
static sht3x_status_t sht3x_read_id(void *self)
{
    sht3x_status_t ret    = SHT3X_OK;
    uint16_t       status = 0U;

    //1. 检查输入参数
    if (NULL == self)
    {
#ifdef DEBUG
        DEBUG_OUT("sht3x_read_id arg is null");
#endif
        ret = SHT3X_ERRORPARAMETER;
        return ret;
    }

    bsp_sht3x_driver_t *driver = (bsp_sht3x_driver_t *)self;

    //2. 检查驱动是否已经初始化
    if (SHT3X_INIT_NO == driver->is_iic_driver_init)
    {
#ifdef DEBUG
        DEBUG_OUT("sht3x_read_id: driver not initialized");
#endif
        ret = SHT3X_ERRORRESOURCE;
        return ret;
    }

    //3. 检查 IIC 接口是否有效
    if (SHT3X_OK != sht3x_iic_port_valid(driver->p_iic_port))
    {
#ifdef DEBUG
        DEBUG_OUT("sht3x_read_id: iic port invalid");
#endif
        ret = SHT3X_ERRORPARAMETER;
        return ret;
    }

    //4. 读取状态寄存器,确认设备存在且数据完整
    ret = sht3x_read_status_register(driver, &status);
    if (SHT3X_OK != ret)
    {
#ifdef DEBUG
        DEBUG_OUT("sht3x_read_id: read status failed");
#endif
        return ret;
    }

#ifdef DEBUG
    DEBUG_OUT("sht3x read id is SUCCESS!!!");
#endif

    return ret;
}


/**
 * @brief 读取一次温度与湿度数据。
 *
 * @param self 驱动对象。
 * @return SHT3X_OK 成功；其他状态码表示未初始化、通信或校验错误。
 */
static sht3x_status_t sht3x_read_hum_and_temp(void *const self)
{
    sht3x_status_t ret         = SHT3X_OK;
    uint16_t       raw_temp    = 0U;
    uint16_t       raw_humi    = 0U;
    float          temperature = 0.0f;
    float          humidity    = 0.0f;

    //1. 检查输入参数
    if (NULL == self)
    {
#ifdef DEBUG
        DEBUG_OUT("sht3x_read_hum_and_temp arg is null");
#endif
        ret = SHT3X_ERRORPARAMETER;
        return ret;
    }

    bsp_sht3x_driver_t *driver = (bsp_sht3x_driver_t *)self;

    //2. 检查驱动是否已经初始化
    if (SHT3X_INIT_NO == driver->is_iic_driver_init)
    {
#ifdef DEBUG
        DEBUG_OUT("sht3x_read_hum_and_temp: not initialized");
#endif
        ret = SHT3X_ERRORRESOURCE;
        return ret;
    }

    //3. 检查 IIC 接口与数据存储是否有效
    if (SHT3X_OK != sht3x_iic_port_valid(driver->p_iic_port))
    {
#ifdef DEBUG
        DEBUG_OUT("sht3x_read_hum_and_temp: iic port invalid");
#endif
        ret = SHT3X_ERRORPARAMETER;
        return ret;
    }

    if (NULL == driver->humi_and_temp_data)
    {
#ifdef DEBUG
        DEBUG_OUT("sht3x_read_hum_and_temp: data buffer is null");
#endif
        ret = SHT3X_ERRORRESOURCE;
        return ret;
    }

    //4. 读取并校验温度、湿度原始数据
    ret = sht3x_read_measurement(driver, &raw_temp, &raw_humi);
    if (SHT3X_OK != ret)
    {
#ifdef DEBUG
        DEBUG_OUT("sht3x_read_hum_and_temp: read measurement failed");
#endif
        return ret;
    }

    //5. 将原始值换算为物理量
    humidity = SHT3X_HUMI_SCALE *
               ((float)raw_humi / SHT3X_RAW_DATA_MAX);
    temperature = SHT3X_TEMP_OFFSET +
                  (SHT3X_TEMP_SCALE *
                   ((float)raw_temp / SHT3X_RAW_DATA_MAX));

    //6. 在临界区内更新共享数据
#ifndef HARDWARE_IIC
    if ((NULL == driver->p_iic_port->pf_critical_enter) ||
        (NULL == driver->p_iic_port->pf_critical_exti))
    {
        ret = SHT3X_ERRORPARAMETER;
        return ret;
    }

    ret = driver->p_iic_port->pf_critical_enter();
    if (SHT3X_OK != ret)
    {
#ifdef DEBUG
        DEBUG_OUT("sht3x_read_hum_and_temp: critical enter failed");
#endif
        return ret;
    }
#endif

    driver->humi_and_temp_data->humi = humidity;
    driver->humi_and_temp_data->temp = temperature;

#ifndef HARDWARE_IIC
    ret = driver->p_iic_port->pf_critical_exti();
#endif

    return ret;
}


/**
 * @brief 使 SHT3x 进入低功耗空闲状态。
 *
 * SHT3x 无独立休眠命令,发送 break 命令停止周期测量后,传感器
 * 会自动进入空闲模式以降低功耗。
 *
 * @param self 驱动对象。
 * @return SHT3X_OK 成功；其他状态码表示未初始化或通信错误。
 */
static sht3x_status_t sht3x_hibernating(void *self)
{
    sht3x_status_t ret = SHT3X_OK;

    //1. 检查输入参数
    if (NULL == self)
    {
#ifdef DEBUG
        DEBUG_OUT("sht3x_hibernating arg is null");
#endif
        ret = SHT3X_ERRORPARAMETER;
        return ret;
    }

    bsp_sht3x_driver_t *driver = (bsp_sht3x_driver_t *)self;

    //2. 检查驱动是否已经初始化
    if (SHT3X_INIT_NO == driver->is_iic_driver_init)
    {
#ifdef DEBUG
        DEBUG_OUT("sht3x_hibernating: driver not initialized");
#endif
        ret = SHT3X_ERRORRESOURCE;
        return ret;
    }

    //3. 检查 IIC 接口是否有效
    if (SHT3X_OK != sht3x_iic_port_valid(driver->p_iic_port))
    {
#ifdef DEBUG
        DEBUG_OUT("sht3x_hibernating: iic port invalid");
#endif
        ret = SHT3X_ERRORPARAMETER;
        return ret;
    }

    //4. 发送 break 命令,停止周期测量并进入空闲模式
    ret = sht3x_send_command(driver, SHT3X_CMD_BREAK);
    if (SHT3X_OK != ret)
    {
#ifdef DEBUG
        DEBUG_OUT("sht3x_hibernating: send break command failed");
#endif
        return ret;
    }

    //5. 等待传感器进入空闲模式
    ret = sht3x_delay_ms(driver, SHT3X_COMMAND_DELAY_MS);
    if (SHT3X_OK != ret)
    {
        return ret;
    }

#ifdef DEBUG
    DEBUG_OUT("sht3x hibernating is SUCCESS!!!");
#endif

    return ret;
}


/**
 * @brief 唤醒 SHT3x。
 *
 * SHT3x 无独立唤醒命令,发送 break 命令可将传感器带回可接收
 * 命令的空闲状态,随后等待命令处理时间。
 *
 * @param self 驱动对象。
 * @return SHT3X_OK 成功；其他状态码表示未初始化或通信错误。
 */
static sht3x_status_t sht3x_wakeup(void *self)
{
    sht3x_status_t ret = SHT3X_OK;

    //1. 检查输入参数
    if (NULL == self)
    {
#ifdef DEBUG
        DEBUG_OUT("sht3x_wakeup arg is null");
#endif
        ret = SHT3X_ERRORPARAMETER;
        return ret;
    }

    bsp_sht3x_driver_t *driver = (bsp_sht3x_driver_t *)self;

    //2. 检查驱动是否已经初始化
    if (SHT3X_INIT_NO == driver->is_iic_driver_init)
    {
#ifdef DEBUG
        DEBUG_OUT("sht3x_wakeup: driver not initialized");
#endif
        ret = SHT3X_ERRORRESOURCE;
        return ret;
    }

    //3. 检查 IIC 接口是否有效
    if (SHT3X_OK != sht3x_iic_port_valid(driver->p_iic_port))
    {
#ifdef DEBUG
        DEBUG_OUT("sht3x_wakeup: iic port invalid");
#endif
        ret = SHT3X_ERRORPARAMETER;
        return ret;
    }

    //4. 发送 break 命令,使传感器恢复接收命令的状态
    ret = sht3x_send_command(driver, SHT3X_CMD_BREAK);
    if (SHT3X_OK != ret)
    {
#ifdef DEBUG
        DEBUG_OUT("sht3x_wakeup: send break command failed");
#endif
        return ret;
    }

    //5. 等待传感器恢复
    ret = sht3x_delay_ms(driver, SHT3X_COMMAND_DELAY_MS);
    if (SHT3X_OK != ret)
    {
        return ret;
    }

#ifdef DEBUG
    DEBUG_OUT("sht3x wakeup is SUCCESS!!!");
#endif

    return ret;
}
//***********************Interfaces implemented internally********************//


/**
 * @brief 实例化 SHT3x 驱动对象。
 *
 * 校验输入参数,绑定外部接口与内部接口,完成数据存储初始化,
 * 然后执行设备初始化。
 *
 * @param self           驱动对象。
 * @param sht3x_need_arg 外部提供的接口集合。
 * @return SHT3X_OK 成功；其他状态码表示参数、资源或通信错误。
 */
sht3x_status_t bsp_sht3x_driver_inst(bsp_sht3x_driver_t   *const          self,
                                     sht3x_need_arg_t     *const sht3x_need_arg)
{
    sht3x_status_t      ret = SHT3X_OK;
    static sht3x_humi_and_temp_t sht3x_humi_and_temp_data = {0};

    //1. 检测输入参数是否合法
    if ((NULL == self)                                  ||
        (NULL == sht3x_need_arg)                        ||
        (NULL == sht3x_need_arg->p_get_time_base)       ||
        (NULL == sht3x_need_arg->p_get_time_base->pf_get_time_base) ||
        (NULL == sht3x_need_arg->p_iic_port)
#ifdef OS_SUPPROT
        || (NULL == sht3x_need_arg->pf_os_delay_ms)     ||
        (NULL == sht3x_need_arg->pf_os_delay_ms->pf_os_delay)
#endif
       )
    {
#ifdef DEBUG
        DEBUG_OUT("bsp_sht3x_driver_inst arg is null");
#endif
        ret = SHT3X_ERRORPARAMETER;
        return ret;
    }

    //1.1 检测 IIC 接口集合是否完整
    if (SHT3X_OK != sht3x_iic_port_valid(sht3x_need_arg->p_iic_port))
    {
#ifdef DEBUG
        DEBUG_OUT("bsp_sht3x_driver_inst iic port invalid");
#endif
        ret = SHT3X_ERRORPARAMETER;
        return ret;
    }

    //1.2 检测驱动是否已经初始化过
    if (SHT3X_INIT_YES == self->is_iic_driver_init)
    {
#ifdef DEBUG
        DEBUG_OUT("sht3x has already been initialized");
#endif
        ret = SHT3X_ERRORRESOURCE;
        return ret;
    }

    //2. 绑定由外部提供的接口
    self->p_get_time_base = sht3x_need_arg->p_get_time_base;
    self->p_iic_port      = sht3x_need_arg->p_iic_port;
#ifdef OS_SUPPROT
    self->pf_os_delay_ms  = sht3x_need_arg->pf_os_delay_ms;
#endif

    //3. 绑定由驱动内部实现的接口
    self->pf_init              = sht3x_init;
    self->pf_deinit            = sht3x_deinit;
    self->pf_check_status      = sht3x_check_status;
    self->pf_read_id           = sht3x_read_id;
    self->pf_read_hum_and_temp = sht3x_read_hum_and_temp;
    self->pf_hibernating       = sht3x_hibernating;
    self->pf_wakeup            = sht3x_wakeup;

    //4. 初始化温湿度数据存储
    sht3x_humi_and_temp_data.humi = 0.0f;
    sht3x_humi_and_temp_data.temp = 0.0f;
    self->humi_and_temp_data      = &sht3x_humi_and_temp_data;

    //5. 执行设备初始化
    ret = self->pf_init(self);
    if (SHT3X_OK != ret)
    {
        //6. 初始化失败,清除已绑定的外部接口,避免错误状态
        self->is_iic_driver_init   = SHT3X_INIT_NO;
        self->humi_and_temp_data   = NULL;
        self->p_get_time_base      = NULL;
        self->p_iic_port           = NULL;
#ifdef OS_SUPPROT
        self->pf_os_delay_ms       = NULL;
#endif
        self->pf_init              = NULL;
        self->pf_deinit            = NULL;
        self->pf_check_status      = NULL;
        self->pf_read_id           = NULL;
        self->pf_read_hum_and_temp = NULL;
        self->pf_hibernating       = NULL;
        self->pf_wakeup            = NULL;

#ifdef DEBUG
        DEBUG_OUT("bsp_sht3x_driver_inst init failed");
#endif
        return ret;
    }

    //7. 更新驱动状态
    self->is_iic_driver_init = SHT3X_INIT_YES;

#ifdef DEBUG
    DEBUG_OUT("sht3x has been initialized successfully");
#endif

    return ret;
}