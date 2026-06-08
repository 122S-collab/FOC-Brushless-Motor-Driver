/*
* This source file is part of the EtherCAT Slave Stack Code licensed by Beckhoff Automation GmbH & Co KG, 33415 Verl, Germany.
* The corresponding license agreement applies. This hint shall not be removed.
*/

/**
 * \addtogroup DPort-ECT DPort-ECT
 * @{
 */

/**
\file DPort-ECT.h
\brief 【应用层头文件】声明EtherCAT从站需要实现的回调函数
       这些函数会被Beckhoff SSC协议栈在状态切换时自动调用

\version 1.0.0.11
 */

 
 #ifndef _DPORT_ECT_H_
#define _DPORT_ECT_H_


/*-----------------------------------------------------------------------------------------
------
------    Includes
------
-----------------------------------------------------------------------------------------*/
#include "ecat_def.h"     /* EtherCAT全局配置定义（SSC版本、数据类型等）*/

#include "ecatappl.h"     /* SSC应用层头文件（PDI_Isr、Sync0_Isr等标准接口声明）*/

/*-----------------------------------------------------------------------------------------
------
------    Defines and Types
------
-----------------------------------------------------------------------------------------*/

#endif //_DPORT_ECT_H_

// 【关键】引入自定义对象字典——这里定义了EtherCAT通信的数据结构体
// 包括：TxPDO结构体（从站→主站：位置/速度/电流）、RxPDO结构体（主站→从站：目标位置/速度）
#include "DPort-ECTObjects.h"


#if defined(_DPORT_ECT_) && (_DPORT_ECT_ == 1)
    #define PROTO            /* 在.c文件中编译时，PROTO为空（定义变量）*/
#else
    #define PROTO extern     /* 在.h文件中被其他文件include时，PROTO=extern（声明变量）*/
#endif


/* ========================== 核心回调函数声明 ========================== */

/** ★ APPL_Application(): EtherCAT过程数据处理的入口——最重要的函数！
 *  当Sync0中断到达时被调用（或主循环中轮询调用，如果没有DC同步的话）
 *  在这里完成：读取主站发的目标值 → 写入FOC控制变量 → 读取FOC实际值 → 写入TxPDO反馈给主站
 */
PROTO void APPL_Application(void);

/** APPL_GetDeviceID(): 返回从站硬件ID（用于Explicit Device Identification）*/
#if EXPLICIT_DEVICE_ID
PROTO UINT16 APPL_GetDeviceID(void);
#endif

/* ========================== 状态机回调函数 ========================== */
/* 这些函数在EtherCAT从站状态切换时被SSC调用，返回ALSTATUSCODE_NOERROR表示允许切换 */

/** APPL_AckErrorInd(): 主站确认错误后调用 */
PROTO void   APPL_AckErrorInd(UINT16 stateTrans);
/** APPL_StartMailboxHandler(): Init→PreOp 切换时调用（启用邮箱通信/SDO） */
PROTO UINT16 APPL_StartMailboxHandler(void);
/** APPL_StopMailboxHandler(): PreOp→Init 切换时调用（停用邮箱通信） */
PROTO UINT16 APPL_StopMailboxHandler(void);
/** APPL_StartInputHandler(): PreOp→SafeOp 切换时调用（启用输入PDO） */
PROTO UINT16 APPL_StartInputHandler(UINT16 *pIntMask);
/** APPL_StopInputHandler(): SafeOp→PreOp 切换时调用 */
PROTO UINT16 APPL_StopInputHandler(void);
/** APPL_StartOutputHandler(): SafeOp→Op 切换时调用（启用输出PDO） */
PROTO UINT16 APPL_StartOutputHandler(void);
/** APPL_StopOutputHandler(): Op→SafeOp 切换时调用 */
PROTO UINT16 APPL_StopOutputHandler(void);

/* ========================== PDO映射函数 ========================== */

/** APPL_GenerateMapping(): 根据对象字典中0x1C12/0x1C13的PDO分配，
 *  自动计算TxPDO和RxPDO的字节长度 */
PROTO UINT16 APPL_GenerateMapping(UINT16 *pInputSize,UINT16 *pOutputSize);

/** APPL_InputMapping(): 【TxPDO方向】将应用层数据（位置、速度、电流）拷贝到ESCM内存，
 *  等待ESC硬件在下一帧到达时"飞读"出去 */
PROTO void APPL_InputMapping(UINT16* pData);
/** APPL_OutputMapping(): 【RxPDO方向】将ESC内存中主站发来的数据拷贝到应用层结构体 */
PROTO void APPL_OutputMapping(UINT16* pData);

#undef PROTO
/** @}*/

