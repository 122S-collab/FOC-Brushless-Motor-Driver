/*******************************************************************************
:*                                 AWorks
:*                       ----------------------------
:*                       innovating embedded platform
:*
:* Copyright (c) 2001-present Guangzhou ZHIYUAN Electronics Co., Ltd.
:* ALL rights reserved.
:* The License of this software follows LGPL v2.1.
:* Contact: http://www.zlg.cn/
:********************************************************************************/

/**
 * @file beckhoff_drv.c
 * @brief 【Beckhoff ESC (ET1100) SPI驱动——最底层的硬件通信】
 *
 * 这个文件实现了通过SPI接口读写ET1100 ESC芯片内部寄存器/DPRAM的函数。
 *
 * ET1100是Beckhoff的EtherCAT从站控制器芯片，通过SPI与主控MCU通信。
 * 所有对ESC的操作（读写寄存器、读写过程数据、读事件状态）最终都经过这里。
 *
 * SPI通信格式:
 *   ESC使用"地址阶段 + 数据阶段"的SPI帧格式
 *   - 地址阶段: 发送1-3字节地址 + 读(0x02)/写(0x04)命令
 *   - 数据阶段: 读/写数据字节
 *
 * 地址模式:
 *   - 2字节地址: 地址范围 0x0000~0x0FFF
 *   - 3字节地址: 地址范围 0x1000~0xFFFF
 *   自动根据address值选择模式
 */

#include "beckhoff_drv.h"
#include "esc_port.h"

/** 联合体: 将2字节拼成1个UINT16，方便读取16位AL事件寄存器 */
typedef union
{
    uint8_t  byte[2];
    uint16_t word;
}alevent;

/** ESC SPI命令 */
#define __ESC_RD                     (0x02)   /* 读命令 */
#define __ESC_RWS                    (0x03U)  /* 读+等待状态 */
#define __ESC_WR                     (0x04U)  /* 写命令 */

/** AL事件寄存器地址 */
#define __ESC_ALEVENT_OFFSET         (0x220U) /* 0x0220: AL Event Request */

#define __ADDR_MODE_BYTE_MAX         (4U)     /* 地址阶段最大字节数 */

/**
 * @brief 【SPI地址阶段】
 * 在读写数据之前，需要先发送地址和命令给ESC芯片。
 *
 * SPI帧格式（地址阶段）:
 *   byte[0]: address[15:8] (高地址)
 *   byte[1]: address[7:0]<<3 | command (低地址左移3位 + 命令)
 *   如果是3字节地址模式:
 *   byte[1]: (address[7:0]<<3) | 0x06
 *   byte[2]: (address[15:8] & 0x0E) | (command << 2)
 *
 * 地址模式判断: (address + 8) & ~0x1FFF → 非0则需要3字节寻址
 *
 * @param address ESC内部寄存器地址
 * @param command 读(0x02)/写(0x04)/读等(0x03)
 */
static void __handle_setup_phase(uint16_t address, uint8_t command)
{
    uint8_t tx_data[__ADDR_MODE_BYTE_MAX] = {0, 0, 0, 0}, tx_len = 0;

    /* byte[0] = address[15:8] (高8位) */
    tx_data[0] = address >> 5;
    tx_len++;

    /* 判断2字节还是3字节地址模式 */
    if((address + 8) & ~0x1fff)
    {
        /* 3字节地址模式: 地址超过0x0FFF */
        tx_data[1] = (address << 3) + 0x06;
        tx_data[2] = ((address >> 8) & 0x0e) + (command << 2);
        tx_len += 2;
    }
    else
    {
        /* 2字节地址模式: 地址在0x0000~0x0FFF范围内 */
        tx_data[1] = (address << 3) | command;
        tx_len++;
    }

    /* 如果是读命令(0x03)，需要额外发送一个等待字节0xFF */
    if(__ESC_RWS == command)
    {
        tx_data[tx_len] = 0xff;
        tx_len++;
    }

    /* 通过SPI发送地址阶段数据 */
    __ECAT_SPI_WRITE(tx_data, tx_len);
}

/**
 * @brief 【从ESC读取数据——非中断版本】
 *
 * 实现方式: 逐字节读取，每读一个字节:
 *   1. 关全局中断（防止被PDI/Syncx中断打断SPI时序）
 *   2. 拉低CS片选
 *   3. 发送地址+读命令
 *   4. SPI收发1字节
 *   5. 拉高CS片选
 *   6. 开全局中断
 *
 * 设计考虑: 逐字节而非连续读，是为了允许PDI_Isr/Syncx_Isr在字节之间插入执行
 * （提高实时性，降低中断延迟）
 *
 * @param p_data  输出缓冲区
 * @param address ESC寄存器地址
 * @param len     读取字节数
 */
void aw_ecat_esc_read(void *p_data, uint16_t address, uint16_t len)
{
    uint8_t tx_data = 0xFF;

    while(len-- > 0)
    {
        __ECAT_DISABLE_ALL_IRQ();           /* 关中断——保护SPI操作原子性 */
        __ECAT_SPI_CS_SELECT();             /* 拉低CS片选 */
        __handle_setup_phase(address,       /* 发送地址+读命令 */
                            __ESC_RWS
                            );
        __ECAT_SPI_WRITE_AND_READ(&tx_data, p_data, 1); /* 读1字节 */
        __ECAT_SPI_CS_DESELECT();           /* 拉高CS片选 */
        __ECAT_ENABLE_ALL_IRQ();            /* 开中断——释放给PDI/Syncx */
        p_data = ((uint8_t*)p_data) + 1;    /* 指针前进 */
        address++;                          /* 地址递增 */
    }
}

/**
 * @brief 【从ESC读取数据——中断版本】
 *
 * 与非中断版本的区别: 整段读取在关中断环境下进行，效率更高但不能被打断
 * 用于PDI_Isr/Syncx_Isr内部（此时已经处于中断上下文）
 *
 * 最后1字节前发送0x00（继续读），最后一字节时发送0xFF（通知ESC本次读结束）
 */
void aw_ecat_esc_read_isr(void *p_data, uint16_t address, uint16_t len)
{
    uint8_t tx_data = 0x00U;

    __ECAT_DISABLE_ALL_IRQ();
    __ECAT_SPI_CS_SELECT();
    __handle_setup_phase(address, __ESC_RWS);

    /* 前 len-1 字节: 发送0x00 (继续读下一字节) */
    while(len-- > 1)
    {
        __ECAT_SPI_WRITE_AND_READ(&tx_data, p_data, 1);
        p_data = ((uint8_t*)p_data) + 1;
    }

    /* 最后1字节: 发送0xFF (读完后结束) */
    tx_data = 0xFFU;
    __ECAT_SPI_WRITE_AND_READ(&tx_data, (uint8_t*)p_data, 1);
    __ECAT_SPI_CS_DESELECT();
    __ECAT_ENABLE_ALL_IRQ();
}

/**
 * @brief 【向ESC写入数据——非中断版本】
 *
 * 同样逐字节写入，每次操作之间开关中断以保持实时性
 */
void aw_ecat_esc_write(void *p_data, uint16_t address, uint16_t len)
{
    while(len-- > 0)
    {
        __ECAT_DISABLE_ALL_IRQ();
        __ECAT_SPI_CS_SELECT();
        __handle_setup_phase(address, __ESC_WR);    /* 写命令 */
        __ECAT_SPI_WRITE(p_data, 1);                /* 写1字节 */
        __ECAT_SPI_CS_DESELECT();
        __ECAT_ENABLE_ALL_IRQ();
        p_data = ((uint8_t*)p_data) + 1;
        address++;
    }
}

/**
 * @brief 【向ESC写入数据——中断版本】
 * 连续写入，不中间释放中断（用于中断上下文）
 */
void aw_ecat_esc_write_isr(void *p_data, uint16_t address, uint16_t len)
{
    __ECAT_DISABLE_ALL_IRQ();
    __ECAT_SPI_CS_SELECT();
    __handle_setup_phase(address, __ESC_WR);
    __ECAT_SPI_WRITE(p_data, len);
    __ECAT_SPI_CS_DESELECT();
    __ECAT_ENABLE_ALL_IRQ();
}

/**
 * @brief 读取AL事件寄存器(0x0220)——非中断版
 * 返回当前触发了哪些事件（SM变化、PDI看门狗等）
 */
uint16_t aw_ecat_esc_get_alevent_reg(void)
{
    alevent esc_alevent_reg;
    aw_ecat_esc_read((void*)(&(esc_alevent_reg.word)),
                        __ESC_ALEVENT_OFFSET,
                        sizeof(alevent));
    return esc_alevent_reg.word;
}

/**
 * @brief 读取AL事件寄存器(0x0220)——中断版
 */
uint16_t aw_ecat_esc_get_alevent_reg_isr(void)
{
    alevent esc_alevent_reg;
    aw_ecat_esc_read_isr((void*)(&(esc_alevent_reg.word)),
                        __ESC_ALEVENT_OFFSET,
                        sizeof(alevent));
    return esc_alevent_reg.word;
}
