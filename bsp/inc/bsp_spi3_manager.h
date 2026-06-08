/*
*********************************************************************************************************
*
*	模块名称 : SPI3外设管理
*	文件名称 : bsp_spi3_manager.h
*	版    本 : V1.0
*	说    明 :
*	修改记录 :
*		版本号  日期         作者      说明
*		V1.0    2025-03-09  astronG   正式发布
*
*	Copyright (C), 2020-2030, astronG
*
*********************************************************************************************************
*/

/**
 * @file bsp_spi3_manager.h
 * @brief 【SPI3复用管理——一根SPI总线挂两个外设】
 *
 * 为什么需要这个?
 *   STM32G474的SPI3同时连接了:
 *     1. LCD屏幕   — 用于显示FOC状态
 *     2. DPort-ECT — EtherCAT ESC芯片
 *   两个外设不能同时操作SPI，需要分时复用+重新初始化SPI配置
 *
 * 切换方式:
 *   - 程序自动切换: 当需要EtherCAT通信时，调用 bsp_spi3_ECAT_Init()
 *   - 按键手动切换: K1+K2 同时按下可以切换SPI3归属
 */

#ifndef __BSP_SPI3_MANAGER_H
#define __BSP_SPI3_MANAGER_H

/* SPI控制外设枚举 */
typedef enum {
    CONTROL_LCD     	= 0, // SPI3驱动LCD屏幕
    CONTROL_ECAT        = 1, // SPI3驱动EtherCAT ESC芯片
} tSPICtrl;

/* 全局变量: 当前SPI3由谁控制 */
extern volatile int32_t SPI3_Ctrl;

/* 提供给其他C文件调用的函数 */
void bsp_spi3_manager_init(void);    /* 初始化: 默认归LCD使用 */
void bsp_spi3_Lcd_Init(void);        /* 切换到LCD模式(重新配置SPI3为LCD参数) */
void bsp_spi3_ECAT_Init(void);       /* 切换到ECAT模式(重新配置SPI3为ECAT参数) */

#endif
