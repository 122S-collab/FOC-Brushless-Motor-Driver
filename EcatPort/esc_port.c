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
 * @file esc_port.c
 * @brief 【ESC端口层——GPIO中断处理 & LED控制】
 *
 * 这个文件处理来自ESC芯片的硬件中断信号:
 *
 * 【三根中断线】
 *   - ECAT_INT (EXTI4):  PDI中断 — ESC有事件需要MCU处理时触发
 *   - SYNC0 (EXTI5):     Sync0中断 — 分布式时钟的同步信号0
 *   - SYNC1 (EXTI6):     Sync1中断 — 分布式时钟的同步信号1（通常比Sync0稍晚）
 *
 * 【中断处理流程】
 *   DPort-ECT模块引脚 → STM32 EXTI中断 → HAL_GPIO_EXTI_Callback
 *       → 根据GPIO_Pin判断是哪个中断
 *           → ECAT_INT → PDI_Isr()    (SSC: 处理ESC事件, 刷新PDO)
 *           → SYNC0    → Sync0_Isr()  (SSC: 核心! DC同步触发数据交换)
 *           → SYNC1    → Sync1_Isr()  (SSC: DC同步第二通道)
 */

#include "esc_port.h"

/**
 * @brief 【控制运行/错误指示灯】
 * run_led: 指示EtherCAT状态（亮=Op, 闪烁=PreOp/SafeOp, 灭=Init）
 * err_led: 错误指示（亮=有错误）
 *
 * 注意: err_led的代码被注释掉了，可能是因为没有独立的ERR LED引脚
 */
void aw_ecat_uc_set_led(uint8_t run_led, uint8_t err_led)
{
    run_led ? HAL_GPIO_WritePin(LED3_GPIO_Port, LED3_Pin, GPIO_PIN_SET):
              HAL_GPIO_WritePin(LED3_GPIO_Port, LED3_Pin, GPIO_PIN_RESET);

//    err_led ? HAL_GPIO_WritePin(ERR_GPIO_Port, ERR_Pin, GPIO_PIN_RESET):
//              HAL_GPIO_WritePin(ERR_GPIO_Port, ERR_Pin, GPIO_PIN_SET);
}

/**
 * @brief 【GPIO EXTI中断回调——ESC中断分发入口】
 *
 * 这是HAL库的EXTI中断统一回调函数，根据触发引脚判断是哪根ESC中断线:
 *
 *   ECAT_INT 触发 → PDI_Isr():
 *     处理ESC事件（SM变化、邮箱数据到达等），然后更新过程数据
 *
 *   SYNC0 触发 → Sync0_Isr():
 *     ★ 最重要的中断！DC同步的核心：
 *     所有从站在同一微秒级时刻触发，执行:
 *       1. OutputMapping: 将主站最新数据从ESC DPRAM读到应用层
 *       2. APPL_Application: 主站指令→FOC + FOC反馈→TxPDO
 *       3. InputMapping: 将反馈数据写入ESC DPRAM，供下一帧"飞读"
 *
 *   SYNC1 触发 → Sync1_Isr():
 *     DC同步的第二触发点（如先读输入再到此处写输出，实现输入到输出的确定延时）
 *
 * @param GPIO_Pin 触发中断的引脚
 */
void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{
#if AL_EVENT_ENABLED
    /* PDI中断: ESC有事件需要处理 */
    if(GPIO_Pin == ECAT_INT_Pin)
    {
        extern void PDI_Isr();
        PDI_Isr();
    }
#endif

#if DC_SUPPORTED
    /* Sync0中断: DC同步信号0 —— 核心实时数据交换点 */
    if(GPIO_Pin == SYNC0_Pin)
    {
        extern void Sync0_Isr();
        Sync0_Isr();
    }
    /* Sync1中断: DC同步信号1 */
    else if(GPIO_Pin == SYNC1_Pin)
    {
        extern void Sync1_Isr();
        Sync1_Isr();
    }
#endif
}
