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
 * @file aw_ecat_ssc.h
 * @brief 【EtherCAT硬件抽象层——SSC协议栈与硬件的桥梁】
 *
 * Beckhoff SSC协议栈不直接操作硬件，而是通过宏来调用硬件接口。
 * 这个文件就是把这些宏"翻译"成你实际硬件的函数调用。
 *
 * 主要映射:
 *   SSC宏                  → 实际函数
 *   HW_EscRead()           → aw_ecat_esc_read()     [SPI读ESC]
 *   HW_EscWrite()          → aw_ecat_esc_write()    [SPI写ESC]
 *   HW_GetALEventRegister() → aw_ecat_esc_get_alevent_reg()  [读事件]
 *   HW_SetLed()            → aw_ecat_uc_set_led()   [LED控制]
 *   HW_GetTimer()          → aw_ecat_timer_get()    [1ms定时器]
 */

#ifndef __AW_ECAT_SSC_H
#define __AW_ECAT_SSC_H

#include <stdlib.h>
#include "beckhoff_drv.h"
#include "timer_port.h"
#include "esc_port.h"

#ifdef __cplusplus
extern "C" {
#endif

/** ESC读命令和写命令标记（实际上在beckhoff_drv.c中也有定义，这里是外部可见版本） */
#define ESC_RD       0x02
#define ESC_WR       0x04

/* ==================== AL事件寄存器访问 ==================== */
/** 读取16位AL事件寄存器(0x0220)——判断哪个事件触发了PDI中断 */
#define HW_GetALEventRegister()                   aw_ecat_esc_get_alevent_reg()
#define HW_GetALEventRegister_Isr()               aw_ecat_esc_get_alevent_reg_isr()

/* ==================== ESC读/写（通用） ==================== */
#define HW_EscRead(pData, Address, Len)           aw_ecat_esc_read(pData, Address, Len)
#define HW_EscReadIsr(pData, Address, Len)        aw_ecat_esc_read_isr(pData, Address, Len)
#define HW_EscWrite(pData, Address, Len)          aw_ecat_esc_write(pData, Address, Len)
#define HW_EscWriteIsr(pData, Address, Len)       aw_ecat_esc_write_isr(pData, Address, Len)

/* ==================== ESC读/写16位 ==================== */
#define HW_EscReadWord(WordValue, Address)        aw_ecat_esc_read((void*)(&WordValue), Address, 2)
#define HW_EscReadWordIsr(WordValue, Address)     aw_ecat_esc_read_isr((void*)(&WordValue), Address, 2)
#define HW_EscWriteWord(WordValue, Address)       aw_ecat_esc_write((void*)(&WordValue), Address, 2)
#define HW_EscWriteWordIsr(WordValue, Address)    aw_ecat_esc_write_isr((void*)(&WordValue), Address, 2)

/* ==================== ESC读/写32位 ==================== */
#define HW_EscReadDWord(DWordValue, Address)      aw_ecat_esc_read((void*)(&DWordValue), Address, 4)
#define HW_EscReadDWordIsr(DWordValue, Address)   aw_ecat_esc_read_isr((void*)(&DWordValue), Address, 4)
#define HW_EscWriteDWord(DWordValue, Address)     aw_ecat_esc_write((void*)(&WordValue), Address, 4)

/* ==================== 邮箱内存访问 ==================== */
/* 邮箱(SDO)数据也在ESC的DPRAM中，所以和普通ESC读写是一样的 */
#define HW_EscReadMbxMem(pData, Address, Len)     aw_ecat_esc_read(pData, Address, Len)
#define HW_EscWriteMbxMem(pData, Address, Len)    aw_ecat_esc_write(pData, Address, Len)

/* ==================== EtherCAT中断全局控制 ==================== */
/** 使能所有EtherCAT相关中断: PDI + Sync0/Sync1 + Timer */
#define ENABLE_ESC_INT()                    \
        do                                  \
        {                                   \
            aw_ecat_esc_pdi_intr_enable();  \
            aw_ecat_esc_syncx_intr_enable();\
            aw_ecat_timer_intr_enable();    \
        }while(0)

/** 禁止所有EtherCAT相关中断 */
#define DISABLE_ESC_INT()                    \
        do                                   \
        {                                    \
            aw_ecat_esc_pdi_intr_disable();  \
            aw_ecat_esc_syncx_intr_disable();\
            aw_ecat_timer_intr_disable();    \
        }while(0)

/* ==================== LED控制 ==================== */
/** SSC协议栈根据从站状态自动控制Run/Error LED的闪烁 */
#define HW_SetLed(RunLed, ErrLed) aw_ecat_uc_set_led(RunLed, ErrLed)

/* ==================== 1ms定时器 ==================== */
#define HW_GetTimer()       aw_ecat_timer_get()
#define HW_ClearTimer()     aw_ecat_timer_clear()
#define ECAT_TIMER_INC_P_MS aw_ecat_timer_inc_p_ms

/* ==================== 内存操作 ==================== */
/** 直接使用标准C库的malloc/free/memcpy/memset */
#define aw_ecat_sys_malloc  malloc
#define aw_ecat_sys_free    free
#define aw_ecat_sys_memcpy  memcpy
#define aw_ecat_sys_memset  memset

#ifdef __cplusplus
}
#endif

#endif
