/*
* This source file is part of the EtherCAT Slave Stack Code licensed by Beckhoff Automation GmbH & Co KG, 33415 Verl, Germany.
* The corresponding license agreement applies. This hint shall not be removed.
*/

/**
 * @addtogroup DPort-ECT DPort-ECT
 * @{
 */

/**
 * @file DPort-ECT.c
 * @brief 【EtherCAT应用层核心实现】—— 这是你需要重点关注的文件！
 *
 * 这个文件的作用：
 *   1. 实现EtherCAT从站状态机各阶段回调（Init→PreOp→SafeOp→Op）
 *   2. 实现PDO映射（主站<->从站数据交换的"翻译层"）
 *   3. 实现APPL_Application()——EtherCAT数据与FOC控制之间的桥梁
 *
 * 数据流向：
 *   主站 → 以太网帧 → ESC(ET1100) → SPI3 → OutputMapping → MODE/INFO结构体
 *                                                  ↓
 *                                        APPL_Application()
 *                                                  ↓
 *                               FOC控制变量(target_position/target_velocity)
 *                               FOC实际值(foc.position/foc.velocity) 
 *                                                  ↓
 *                                        APPL_Application()
 *                                                  ↓
 *   ESC(ET1100) ← SPI3 ← InputMapping ← TxPDO结构体(Pos/Vel/Iq)
 *        ↓
 *   以太网帧 → 主站
 *
 * Created with SSC Tool application parser 1.6.4.0
 * @version 0.0.0.1
 * @note 这段代码基于周立功DPort-ECT模块的SSC示例移植，目前尚未调试通过
 */


/*-----------------------------------------------------------------------------------------
------
------    Includes
------
-----------------------------------------------------------------------------------------*/
#include "ecat_def.h"        /* ETherCAT全局类型定义（UINT16/UINT32等） */
#include "applInterface.h"   /* SSC应用接口（MainInit/MainLoop/ECAT_StateChange声明） */

#define _DPORT_ECT_ 1
#include "DPort-ECT.h"       /* 自己的头文件（此时PROTO=空，所以会定义全局变量） */
#undef _DPORT_ECT_


// ================================================================
// 【状态机回调函数】
// 这些函数在EtherCAT从站状态切换时被SSC自动调用
// 返回 ALSTATUSCODE_NOERROR = 允许切换
// 返回 其他错误码 = 拒绝切换
// 目前全部返回NOERROR，即无条件接受所有状态切换
// ================================================================

/**
 * @brief 【错误确认】主站确认了从站的错误状态后调用
 *        当前为空实现——可以在里面做一些错误恢复操作
 */
void APPL_AckErrorInd(UINT16 stateTrans)
{

}

/**
 * @brief 【Init→PreOp】状态切换回调——启动邮箱通信
 *        进入PreOp后，SDO通信（参数读写）变为可用
 * @return ALSTATUSCODE_NOERROR 允许进入PreOp
 */
UINT16 APPL_StartMailboxHandler(void)
{
    return ALSTATUSCODE_NOERROR;
}

/**
 * @brief 【PreOp→Init】状态切换回调——停止邮箱通信
 *        SDO通信下线
 * @return ALSTATUSCODE_NOERROR
 */
UINT16 APPL_StopMailboxHandler(void)
{
    return ALSTATUSCODE_NOERROR;
}

/**
 * @brief 【PreOp→SafeOp】状态切换回调——启动输入数据处理
 *        进入SafeOp后，TxPDO（从站→主站的数据）开始周期性更新
 *        但RxPDO（主站→从站的数据）此时还不会写入应用层
 * @param pIntMask AL事件掩码（可修改，写入寄存器0x204）
 * @return ALSTATUSCODE_NOERROR
 */
UINT16 APPL_StartInputHandler(UINT16 *pIntMask)
{
    return ALSTATUSCODE_NOERROR;
}

/**
 * @brief 【SafeOp→PreOp】状态切换回调——停止输入处理
 */
UINT16 APPL_StopInputHandler(void)
{
    return ALSTATUSCODE_NOERROR;
}

/**
 * @brief 【SafeOp→Op】状态切换回调——启动输出数据处理 ★
 *        进入Op状态后，RxPDO（主站发来的目标值）正式生效
 *        这是正常运行状态，所有PDO数据双向流通
 * @return ALSTATUSCODE_NOERROR
 */
UINT16 APPL_StartOutputHandler(void)
{
    return ALSTATUSCODE_NOERROR;
}

/**
 * @brief 【Op→SafeOp】状态切换回调——停止输出处理
 *        主站指令不再写入应用层（安全状态）
 */
UINT16 APPL_StopOutputHandler(void)
{
    return ALSTATUSCODE_NOERROR;
}

/**
 * @brief 【PDO映射计算】根据对象字典中配置的PDO分配，自动统计TxPDO和RxPDO字节长度
 *
 * 工作流程：
 *   1. 遍历 0x1C12 (RxPDO分配) → 找到0x1600 (OutputMapping) → 累加各子索引的数据位宽
 *      RxPDO = LED(2字节) + Set_Mode(4字节) + Set_Pos(4字节) + Set_Vel(4字节)
 *      但实际只看 bit[0:7] 得到位宽，最后 (bits+7)>>3 换算成字节
 *   2. 同理遍历 0x1C13 (TxPDO分配) → 找到0x1A00 (InputMapping) → 统计
 *      TxPDO = Pos(4字节float) + Vel(4字节float) + Iq(4字节float) + Mode(4字节int)
 *
 * @param pInputSize  输出：TxPDO的字节长度
 * @param pOutputSize 输出：RxPDO的字节长度
 * @return ALSTATUSCODE_NOERROR 或映射错误码
 */
UINT16 APPL_GenerateMapping(UINT16 *pInputSize,UINT16 *pOutputSize)
{
    UINT16 result = ALSTATUSCODE_NOERROR;
    UINT16 InputSize = 0;
    UINT16 OutputSize = 0;

#if COE_SUPPORTED
    UINT16 PDOAssignEntryCnt = 0;
    OBJCONST TOBJECT OBJMEM * pPDO = NULL;
    UINT16 PDOSubindex0 = 0;
    UINT32 *pPDOEntry = NULL;
    UINT16 PDOEntryCnt = 0;
   
#if MAX_PD_OUTPUT_SIZE > 0
    /* 【RxPDO】扫描对象 0x1C12 (SyncManager2分配) —— 主站发给从站的数据 */
    for(PDOAssignEntryCnt = 0; PDOAssignEntryCnt < sRxPDOassign.u16SubIndex0; PDOAssignEntryCnt++)
    {
        pPDO = OBJ_GetObjectHandle(sRxPDOassign.aEntries[PDOAssignEntryCnt]);
        if(pPDO != NULL)
        {
            PDOSubindex0 = *((UINT16 *)pPDO->pVarPtr);
            for(PDOEntryCnt = 0; PDOEntryCnt < PDOSubindex0; PDOEntryCnt++)
            {
                /* 跳到PDO映射条目，bit[0:7]是该条目的位宽 */
                pPDOEntry = (UINT32 *)(((UINT16 *)pPDO->pVarPtr) + (OBJ_GetEntryOffset((PDOEntryCnt+1),pPDO)>>4));
                OutputSize += (UINT16) ((*pPDOEntry) & 0xFF);
            }
        }
        else
        {
            /* 对象字典中找不到分配的PDO → 映射无效 */
            OutputSize = 0;
            result = ALSTATUSCODE_INVALIDOUTPUTMAPPING;
            break;
        }
    }

    /* bits → bytes: (bits+7)>>3 即向上取整除8 */
    OutputSize = (OutputSize + 7) >> 3;
#endif

#if MAX_PD_INPUT_SIZE > 0
    if(result == 0)
    {
        /* 【TxPDO】扫描对象 0x1C13 (SyncManager3分配) —— 从站发给主站的数据 */
        for(PDOAssignEntryCnt = 0; PDOAssignEntryCnt < sTxPDOassign.u16SubIndex0; PDOAssignEntryCnt++)
        {
            pPDO = OBJ_GetObjectHandle(sTxPDOassign.aEntries[PDOAssignEntryCnt]);
            if(pPDO != NULL)
            {
                PDOSubindex0 = *((UINT16 *)pPDO->pVarPtr);
                for(PDOEntryCnt = 0; PDOEntryCnt < PDOSubindex0; PDOEntryCnt++)
                {
                    pPDOEntry = (UINT32 *)(((UINT16 *)pPDO->pVarPtr) + (OBJ_GetEntryOffset((PDOEntryCnt+1),pPDO)>>4));
                    InputSize += (UINT16) ((*pPDOEntry) & 0xFF);
                }
            }
            else
            {
                InputSize = 0;
                result = ALSTATUSCODE_INVALIDINPUTMAPPING;
                break;
            }
        }
    }
    InputSize = (InputSize + 7) >> 3;
#endif

#else
#if _WIN32
   #pragma message ("Warning: Define 'InputSize' and 'OutputSize'.")
#else
    #warning "Define 'InputSize' and 'OutputSize'."
#endif
#endif

    *pInputSize = InputSize;
    *pOutputSize = OutputSize;
    return result;
}

/**
 * @brief 【TxPDO写入——应用层→ESC内存】
 *        将FOC的反馈数据（位置、速度、电流、模式）拷贝到ESC的DPRAM中
 *        等待下一次EtherCAT帧经过时由ESC硬件"飞读"发给主站
 *
 * 数据排列（按DPort-ECTObjects.h中0x1A00的定义顺序）：
 *   偏移0:  Pos  (REAL32, 4字节) —— FOC实际位置
 *   偏移4:  Vel  (REAL32, 4字节) —— FOC实际速度
 *   偏移8:  Iq   (REAL32, 4字节) —— FOC实际q轴电流
 *   偏移12: Mode (INT32,  4字节) —— 当前控制模式
 *
 * @param pData 指向ESC中TxPDO缓冲区的指针（UINT16*是因为SSC内部按16位对齐）
 */
void APPL_InputMapping(UINT16* pData)
{
    /* 先拷贝 Pos, Vel, Iq 三个float（共12字节） */
    /* 跳过 u16SubIndex0 —— 它是结构体内部管理字段，不需要发给主站 */
    memcpy(pData, &INFO_PDIChannel0x6000.Pos, 3 * sizeof(REAL32));

    /* 计算Mode的偏移量：前面3个float = 12字节 → 6个UINT16 */
    size_t offset_bytes = 3 * sizeof(float);
    size_t offset_u16 = offset_bytes / sizeof(UINT16);

    /* 再拷贝 Mode */
    memcpy(pData + offset_u16, &MODE_PDIChannel0x6010.Mode, sizeof(int32_t));
}

/**
 * @brief 【RxPDO读取——ESC内存→应用层】
 *        当主站发送的EtherCAT帧经过时，ESC硬件已将主站数据"飞写"到DPRAM
 *        本函数将这些数据从ESC DPRAM拷贝到应用层结构体
 *
 * 数据排列（按DPort-ECTObjects.h中0x1600的定义顺序）：
 *   偏移0:  LED1     (UINT8, 1字节) —— 主站控制LED1
 *   偏移1:  LED2     (UINT8, 1字节) —— 主站控制LED2
 *   偏移2:  Set_Mode (INT32, 4字节) —— 主站设置的控制模式
 *   偏移6:  Set_Pos  (REAL32,4字节) —— 主站设置的目标位置
 *   偏移10: Set_Vel  (REAL32,4字节) —— 主站设置的目标速度
 *
 * @param pData 指向ESC中RxPDO缓冲区的指针
 */
void APPL_OutputMapping(UINT16* pData)
{
    /* LED数据在最前面，共2字节 */
    LED_PDOChannel0x7000.LED1 = *((UINT8*)pData + 0);
    LED_PDOChannel0x7000.LED2 = *((UINT8*)pData + 1);

    /* Set_Mode 偏移：LED占2字节 */
    size_t mode_offset_bytes = 2;
    size_t mode_offset_u16 = mode_offset_bytes / sizeof(UINT16);
    memcpy(&MODE_PDOChannel0x7010.Set_Mode,
           pData + mode_offset_u16,
           sizeof(int32_t));

    /* Set_Pos/Set_Vel 偏移：前面 LED(2) + Set_Mode(4) = 6字节 */
    size_t info_offset_bytes = 6;
    size_t info_offset_u16 = info_offset_bytes / sizeof(UINT16);
    memcpy(&INFO_PDOChannel0x7020.Set_Pos,
           pData + info_offset_u16,
           2 * sizeof(float));  /* Set_Pos + Set_Vel 连续存放 */
}

/**
 * @brief ★★★【EtherCAT ↔ FOC 桥梁——最核心的函数】★★★
 *
 * 调用时机：
 *   - 如果有DC同步：在Sync0中断服务函数中调用（由esc_port.c中的Sync0_Isr触发）
 *   - 如果没有DC：在主循环MainLoop中调用
 *
 * 数据流（本函数的职责）：
 *   1. 读取主站发来的控制命令（由OutputMapping已写入的结构体）
 *      → 写入Foc全局变量（target_position / target_velocity）
 *      → 切换UsrConfig.control_mode
 *   2. 读取FOC实际运行数据
 *      → 写入TxPDO结构体（INFO_PDIChannel / MODE_PDIChannel）
 *      → 由下次InputMapping拷贝到ESC内存发给主站
 *   3. 控制LED（主站可以远程点亮/熄灭从站的LED）
 *
 * 时序保证：
 *   - __ECAT_DISABLE_ALL_IRQ() / 最后恢复（实际代码中两次调用了DISABLE，可能是bug）
 *   - 确保数据一致性：读取/写入过程中不被其他中断打断
 */
void APPL_Application(void)
{
    /* 关全局中断——保证数据一致性（读/写PDO期间不能被FOC中断打断） */
    __ECAT_DISABLE_ALL_IRQ();

    /* ===== 1. LED控制（演示功能：主站可远程控制从站LED） ===== */
    LED_PDOChannel0x7000.LED1 ? bsp_LedOn(1) : bsp_LedOff(1);
    LED_PDOChannel0x7000.LED2 ? bsp_LedOn(2) : bsp_LedOff(2);

    /* ===== 2. 主站指令 → FOC控制 ===== */
    /* 如果主站设置了非0的控制模式，则切换FOC的模式 */
    if (MODE_PDOChannel0x7010.Set_Mode != 0)
        UsrConfig.control_mode = MODE_PDOChannel0x7010.Set_Mode;

    /* 根据当前控制模式，读取主站发来的目标值 */
    if (UsrConfig.control_mode == CONTROL_MODE_POSITION_RAMP)
        Foc.target_position = INFO_PDOChannel0x7020.Set_Pos;
    else if (UsrConfig.control_mode == CONTROL_MODE_POSITION_PROFILE)
        Foc.target_position = INFO_PDOChannel0x7020.Set_Pos;
    else if (UsrConfig.control_mode == CONTROL_MODE_VELOCITY_RAMP)
        Foc.target_velocity = INFO_PDOChannel0x7020.Set_Vel;

    /* ===== 3. FOC实际值 → TxPDO（反馈给主站） ===== */
    INFO_PDIChannel0x6000.Pos = Foc.position;      /* 当前位置 */
    INFO_PDIChannel0x6000.Vel = Foc.velocity;      /* 当前速度 */
    INFO_PDIChannel0x6000.Iq = Foc.i_q_filt;       /* 当前q轴电流 */
    MODE_PDIChannel0x6010.Mode = UsrConfig.control_mode;  /* 当前控制模式 */

    /* 【注意】这里再次调用了DISABLE，而前面已经关过中断了 */
    /* 可能是笔误或移植遗留——原本应该是 __ECAT_ENABLE_ALL_IRQ() 恢复中断 */
    __ECAT_DISABLE_ALL_IRQ();
}

#if EXPLICIT_DEVICE_ID
/////////////////////////////////////////////////////////////////////////////////////////
/**
 \return    The Explicit Device ID of the EtherCAT slave

 \brief     Read the Explicit Device ID (from an external ID switch)
*////////////////////////////////////////////////////////////////////////////////////////
UINT16 APPL_GetDeviceID()
{
    /* Explicit Device 5 is expected by Explicit Device ID conformance tests*/
    return 0x5;
}
#endif

#if USE_DEFAULT_MAIN
/////////////////////////////////////////////////////////////////////////////////////////
/**

 \brief    This is the main function

*////////////////////////////////////////////////////////////////////////////////////////
#if _PIC24 && EL9800_HW
int main(void)
#elif _WIN32
int main(int argc, char* argv[])
#else
void main(void)
#endif
{
    /* initialize the Hardware and the EtherCAT Slave Controller */
#if FC1100_HW
#if _WIN32
    u16FcInstance = 0;
    if (argc > 1)
    {
        u16FcInstance = atoi(argv[1]);
    }
#endif
    if(HW_Init())
    {
        HW_Release();
        return;
    }
#else
    HW_Init();
#endif
    MainInit();

    bRunApplication = TRUE;
    do
    {
        MainLoop();
        
    } while (bRunApplication == TRUE);

    HW_Release();
#if _PIC24
    return 0;
#endif
}
#endif //#if USE_DEFAULT_MAIN
/** @} */

