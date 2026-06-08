/*******************************************************************************
:*                                 AWorks
:*                       ----------------------------
:*                       innovating embedded platform
:*
:* Copyright (c) 2001-present Guangzhou ZHIYUAN Electronics Co., Ltd.
:* ALL rights reserved.
:*
:* The License of this software follows LGPL v2.1, See the LICENSE for more details:
:* https://opensource.org/licenses/LGPL-2.1
:*
:* Contact information:
:* web site:    http://www.zlg.cn/
:********************************************************************************/

/**
 * @file aw_ecat_ssc.c
 * @brief 【EtherCAT初始化入口——周立功DPort-ECT适配层】
 *
 * 这个文件负责:
 *   1. HW_Init(): 硬件初始化，配置ESC(ET1100)的AL事件掩码寄存器
 *   2. ecat_Init(): 系统启动时调用，初始化SSC协议栈（只调用一次）
 *   3. ecat_main(): 在FreeRTOS任务中周期性调用，驱动SSC状态机和邮箱通信
 *
 * 被调用方式:
 *   - 在 FreeRTOS 的 AppTaskLCD_ECAT 任务中：
 *     先调用 ecat_Init()，之后循环调用 ecat_main()
 *   - 不是main()函数！原SSC示例中的main()已被替换为FreeRTOS任务模式
 */

#include "bsp.h"
#include "aw_ecat_ssc.h"

/** AL事件掩码寄存器地址: 0x0204 (ESC内部寄存器偏移) */
#define __ESC_AL_EVENTMASK_OFFSET (0x0204U)

/**
 * @brief 【ESC硬件初始化——上电时执行一次】
 *
 * 步骤:
 *   1. 向ESC的AL事件掩码寄存器(0x0204)写入0x93
 *      (使能SM0/SM1/SM2变化 + PDI看门狗 等事件中断)
 *   2. 回读确认写入成功（失败则重试）
 *   3. 清零事件掩码（复位）
 *   4. 启动1ms定时器（TIM2），供SSC内部watchdog使用
 *
 * @return 0 = 成功
 */
uint16_t HW_Init(void){
    uint32_t intMask;

    /* 写入0x93到事件掩码，并回读验证 */
    do{
        intMask = 0x93;
#if ESC_32BIT_ACCESS
        HW_EscWriteDWord(intMask, __ESC_AL_EVENTMASK_OFFSET);
#else
        HW_EscWrite(&intMask, __ESC_AL_EVENTMASK_OFFSET, sizeof(intMask));
#endif
        intMask = 0;
#if ESC_32BIT_ACCESS
        HW_EscReadDWord(intMask, __ESC_AL_EVENTMASK_OFFSET);
#else
        HW_EscRead(&intMask, __ESC_AL_EVENTMASK_OFFSET, sizeof(intMask));
#endif
    }while(intMask != 0x93);  /* 读取验证，不匹配则重试 */

    /* 清零掩码（初始不使能事件） */
    intMask = 0;
#if ESC_32BIT_ACCESS
    HW_EscWriteDWord(intMask, __ESC_AL_EVENTMASK_OFFSET);
#else
    HW_EscWrite(&intMask, __ESC_AL_EVENTMASK_OFFSET, sizeof(intMask));
#endif

    /* 启动1ms定时器（TIM2），SSC用其处理watchdog超时等 */
    aw_ecat_timer_start();

    return 0;
}

/**
 * @brief 【EtherCAT协议栈初始化——上电时调用一次】
 *
 * 执行顺序:
 *   1. HW_Init()              — 初始化ESC硬件（SPI通信、事件掩码、定时器）
 *   2. MainInit()             — Beckhoff SSC协议栈初始化
 *        - 解析EEPROM(SII)中的从站信息
 *        - 配置SyncManager 0(邮箱输出)/1(邮箱输入)/2(RxPDO)/3(TxPDO)
 *        - 初始化对象字典
 *        - 从站进入Init状态，等待主站扫描
 *   3. bRunApplication=TRUE   — 允许MainLoop运行
 *
 * 注意: 原来注释掉的 do-while 死循环是SSC示例标配，但在FreeRTOS环境下不能阻塞任务，
 *       所以改为在 ecat_main() 中每次任务循环调用一次 MainLoop()
 */
void ecat_Init(void)
{
    /* 1. 初始化ESC硬件 */
    HW_Init();

    /* 2. 初始化SSC从站协议栈（对象字典、SM、EEPROM解析） */
    extern void MainInit();
    MainInit();

    /* 3. 允许协议栈运行 */
    extern BOOL bRunApplication;
    bRunApplication = TRUE;

    /* 原SSC示例: do { MainLoop(); } while(bRunApplication); */
    /* 已改为FreeRTOS任务中调用 ecat_main() */
}

/**
 * @brief 【EtherCAT主循环——在FreeRTOS任务中周期调用】
 *
 * MainLoop() 完成:
 *   - 检查ESC事件（PDI中断、SM变化）
 *   - 执行EtherCAT状态机(ESM): Init ↔ PreOp ↔ SafeOp ↔ Op
 *   - 处理邮箱通信(SDO协议，用于主站配置参数)
 *   - 如果没有DC同步: 在此调用 APPL_Application()（过程数据交换）
 *
 * 调用频率: 在 AppTaskLCD_ECAT 任务中周期调用
 * 注意: 需要先通过SPI3切换管理器将SPI3分配给ECAT才能正常通信
 */
void ecat_main(void)
{
    extern BOOL bRunApplication;
    if (bRunApplication == TRUE)
    {
        extern void MainLoop();
        MainLoop();
    }
}
