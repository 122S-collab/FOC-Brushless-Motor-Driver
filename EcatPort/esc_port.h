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
 * @file esc_port.h
 * @brief 【ESC硬件端口定义——SPI/GPIO/中断宏封装】
 *
 * 把STM32 HAL库函数封装为SSC协议栈期望的宏接口
 */

#ifndef _PORT_H_
#define _PORT_H_

#include "spi.h"
#include "gpio.h"
#include "ecat_def.h"
#include "bsp.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ==================== SPI通信宏 ==================== */
/* 所有ESC通信都通过 SPI3 + STM32 HAL库 */
#define __ECAT_SPI_READ(p_rx_data, rx_len) \
            HAL_SPI_Receive(&hspi3, p_rx_data, rx_len, HAL_MAX_DELAY)

#define __ECAT_SPI_WRITE(p_tx_data, tx_len) \
            HAL_SPI_Transmit(&hspi3, p_tx_data, tx_len, HAL_MAX_DELAY)

#define __ECAT_SPI_WRITE_AND_READ(p_tx_data, p_rx_data, size) \
            HAL_SPI_TransmitReceive(&hspi3, p_tx_data, p_rx_data, size, HAL_MAX_DELAY)

/* ==================== 片选控制 ==================== */
/* 低电平选中DPort-ECT模块，高电平释放 */
#define __ECAT_SPI_CS_SELECT() \
            HAL_GPIO_WritePin(ECAT_CS_GPIO_Port, ECAT_CS_Pin, GPIO_PIN_RESET)

#define __ECAT_SPI_CS_DESELECT() \
            HAL_GPIO_WritePin(ECAT_CS_GPIO_Port, ECAT_CS_Pin, GPIO_PIN_SET)

/* ==================== 全局中断控制 ==================== */
/* PRIMASK=0 使能全局中断, PRIMASK=1 禁止全局中断(关中断保护临界区) */
#define __ECAT_ENABLE_ALL_IRQ()  __set_PRIMASK(0)
#define __ECAT_DISABLE_ALL_IRQ() __set_PRIMASK(1)

/* ==================== ESC中断使能/禁止 ==================== */

/* PDI中断: ECAT_INT引脚连接到EXTI4 */
#if AL_EVENT_ENABLED
#define aw_ecat_esc_pdi_intr_enable()  HAL_NVIC_EnableIRQ(EXTI4_IRQn)
#define aw_ecat_esc_pdi_intr_disable() HAL_NVIC_DisableIRQ(EXTI4_IRQn)
#else
#define aw_ecat_esc_pdi_intr_enable()
#define aw_ecat_esc_pdi_intr_disable()
#endif

/* Sync0/Sync1中断: SYNC0/SYNC1引脚连接到EXTI9_5 */
/* 注意：这里连续调用了两次EnableIRQ，可能是笔误，但实际效果一样 */
#define aw_ecat_esc_syncx_intr_enable() \
            HAL_NVIC_EnableIRQ(EXTI9_5_IRQn);HAL_NVIC_EnableIRQ(EXTI9_5_IRQn)

#define aw_ecat_esc_syncx_intr_disable() \
            HAL_NVIC_DisableIRQ(EXTI9_5_IRQn);HAL_NVIC_DisableIRQ(EXTI9_5_IRQn)

/* ==================== LED控制 ==================== */
void aw_ecat_uc_set_led(uint8_t run_led, uint8_t err_led);

#ifdef __cplusplus
}
#endif

#endif /* _PORT_H_ */
