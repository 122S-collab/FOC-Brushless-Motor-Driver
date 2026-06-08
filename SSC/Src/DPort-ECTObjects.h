/*
* This source file is part of the EtherCAT Slave Stack Code licensed by Beckhoff Automation GmbH & Co KG, 33415 Verl, Germany.
* The corresponding license agreement applies. This hint shall not be removed.
*/

/**
 * @file DPort-ECTObjects.h
 * @brief 【EtherCAT对象字典——自定义数据对象定义】
 *
 * 这个文件定义了你这个EtherCAT从站"有哪些数据可以交换"。
 * 由SSC Tool根据配置自动生成（如果重新配置需要重新生成）。
 *
 * ===== 对象字典总览 =====
 *
 * 【PDO映射对象】（描述数据的排列规则）
 *   0x1600: RxPDO映射 — 主站→从站 数据的排列方式
 *   0x1A00: TxPDO映射 — 从站→主站 数据的排列方式
 *   0x1C12: SM2分配   — 指向0x1600（RxPDO走SM2通道）
 *   0x1C13: SM3分配   — 指向0x1A00（TxPDO走SM3通道）
 *
 * 【过程数据对象】（实际交换的数据）
 *   TxPDO (从站→主站):
 *     0x6000: INFO_PDIChannel — Pos(位置), Vel(速度), Iq(电流)
 *     0x6010: MODE_PDIChannel — Mode(控制模式)
 *   RxPDO (主站→从站):
 *     0x7000: LED_PDOChannel  — LED1, LED2
 *     0x7010: MODE_PDOChannel — Set_Mode(设置模式)
 *     0x7020: INFO_PDOChannel — Set_Pos(目标位置), Set_Vel(目标速度)
 *   0xF000: 模块化设备配置
 *
 * ===== 数据流向 =====
 *   主站→从站: 以太网→ESC DPRAM →OutputMapping→ APPL_Application →Foc.target_xxx
 *   从站→主站: Foc.xxx →APPL_Application→ InputMapping →ESC DPRAM→ 以太网→主站
 */

#if defined(_DPORT_ECT_) && (_DPORT_ECT_ == 1)
#define PROTO
#else
#define PROTO extern
#endif

/*============================================================================
 * 对象 0x1600: RxPDO映射 (Output mapping 0)
 * 告诉ESC: 主站发来的PDO数据各占多少位，对应哪个对象
 *
 * 映射条目:
 *   SI1→0x7000.1 LED1       (UINT8,  8位)
 *   SI2→0x7000.2 LED2       (UINT8,  8位)
 *   SI3→0x7010.1 Set_Mode   (INT32, 32位)
 *   SI4→0x7020.1 Set_Pos    (REAL32,32位)
 *   SI5→0x7020.2 Set_Vel    (REAL32,32位)
 *   合计: 112位 = 14字节
 *
 * 编码规则(如 0x70000108):
 *   0x7000 = 对象索引, 01 = 子索引, 08 = 位宽
 *============================================================================*/
#ifdef _OBJD_
OBJCONST TSDOINFOENTRYDESC    OBJMEM asEntryDesc0x1600[] = {
{ DEFTYPE_UNSIGNED8 , 0x8 , ACCESS_READ },                       /* SubIndex 0 */
{ DEFTYPE_UNSIGNED32 , 0x20 , ACCESS_READ },                     /* SI1→LED1(0x7000.1) */
{ DEFTYPE_UNSIGNED32 , 0x20 , ACCESS_READ },                     /* SI2→LED2(0x7000.2) */
{ DEFTYPE_UNSIGNED32 , 0x20 , ACCESS_READ },                     /* SI3→Set_Mode */
{ DEFTYPE_UNSIGNED32 , 0x20 , ACCESS_READ },                     /* SI4→Set_Pos */
{ DEFTYPE_UNSIGNED32 , 0x20 , ACCESS_READ }};                    /* SI5→Set_Vel */

OBJCONST UCHAR OBJMEM aName0x1600[] = "Output mapping 0\000"
"SubIndex 001\000"
"SubIndex 002\000"
"SubIndex 003\000"
"SubIndex 004\000"
"SubIndex 005\000\377";
#endif

#ifndef _DPORT_ECT_OBJECTS_H_
typedef struct OBJ_STRUCT_PACKED_START {
UINT16 u16SubIndex0;     /* =5（映射了5个条目）*/
UINT32 SI1;              /* LED1引用 */
UINT32 SI2;              /* LED2引用 */
UINT32 SI3;              /* Set_Mode引用 */
UINT32 SI4;              /* Set_Pos引用 */
UINT32 SI5;              /* Set_Vel引用 */
} OBJ_STRUCT_PACKED_END
TOBJ1600;
#endif

PROTO TOBJ1600 OutputMapping00x1600
#if defined(_DPORT_ECT_) && (_DPORT_ECT_ == 1)
={5,0x70000108,0x70000208,0x70100120,0x70200120,0x70200220}
#endif
;
/** @}*/



/*============================================================================
 * 对象 0x1A00: TxPDO映射 (Input mapping 0)
 * 映射条目(从站→主站):
 *   SI1→0x6000.1 Pos   (REAL32,32位) — 实际位置
 *   SI2→0x6000.2 Vel   (REAL32,32位) — 实际速度
 *   SI3→0x6000.3 Iq    (REAL32,32位) — q轴电流
 *   SI4→0x6010.1 Mode  (INT32, 32位) — 控制模式
 *   合计: 128位 = 16字节
 *============================================================================*/
#ifdef _OBJD_
OBJCONST TSDOINFOENTRYDESC    OBJMEM asEntryDesc0x1A00[] = {
{ DEFTYPE_UNSIGNED8 , 0x8 , ACCESS_READ },
{ DEFTYPE_UNSIGNED32 , 0x20 , ACCESS_READ },                     /* SI1→Pos(0x6000.1) */
{ DEFTYPE_UNSIGNED32 , 0x20 , ACCESS_READ },                     /* SI2→Vel(0x6000.2) */
{ DEFTYPE_UNSIGNED32 , 0x20 , ACCESS_READ },                     /* SI3→Iq(0x6000.3) */
{ DEFTYPE_UNSIGNED32 , 0x20 , ACCESS_READ }};                    /* SI4→Mode(0x6010.1) */

OBJCONST UCHAR OBJMEM aName0x1A00[] = "Input mapping 0\000"
"SubIndex 001\000"
"SubIndex 002\000"
"SubIndex 003\000"
"SubIndex 004\000\377";
#endif

#ifndef _DPORT_ECT_OBJECTS_H_
typedef struct OBJ_STRUCT_PACKED_START {
UINT16 u16SubIndex0;
UINT32 SI1;
UINT32 SI2;
UINT32 SI3;
UINT32 SI4;
} OBJ_STRUCT_PACKED_END
TOBJ1A00;
#endif

PROTO TOBJ1A00 InputMapping00x1A00
#if defined(_DPORT_ECT_) && (_DPORT_ECT_ == 1)
={4,0x60000120,0x60000220,0x60000320,0x60100120}
#endif
;
/** @}*/



/*============================================================================
 * 对象 0x1C12: SM2分配 (SyncManager 2 = RxPDO通道)
 * 内容 = {0x1600}
 *============================================================================*/
#ifdef _OBJD_
OBJCONST TSDOINFOENTRYDESC    OBJMEM asEntryDesc0x1C12[] = {
{ DEFTYPE_UNSIGNED8 , 0x8 , ACCESS_READ },
{ DEFTYPE_UNSIGNED16 , 0x10 , ACCESS_READ }};

OBJCONST UCHAR OBJMEM aName0x1C12[] = "SyncManager 2 assignment\000\377";
#endif

#ifndef _DPORT_ECT_OBJECTS_H_
typedef struct OBJ_STRUCT_PACKED_START {
UINT16   u16SubIndex0;     /* =1 */
UINT16 aEntries[1];        /* 包含0x1600 */
} OBJ_STRUCT_PACKED_END
TOBJ1C12;
#endif

PROTO TOBJ1C12 sRxPDOassign
#if defined(_DPORT_ECT_) && (_DPORT_ECT_ == 1)
={1,{0x1600}}
#endif
;
/** @}*/



/*============================================================================
 * 对象 0x1C13: SM3分配 (SyncManager 3 = TxPDO通道)
 * 内容 = {0x1A00}
 *============================================================================*/
#ifdef _OBJD_
OBJCONST TSDOINFOENTRYDESC    OBJMEM asEntryDesc0x1C13[] = {
{ DEFTYPE_UNSIGNED8 , 0x8 , ACCESS_READ },
{ DEFTYPE_UNSIGNED16 , 0x10 , ACCESS_READ }};

OBJCONST UCHAR OBJMEM aName0x1C13[] = "SyncManager 3 assignment\000\377";
#endif

#ifndef _DPORT_ECT_OBJECTS_H_
typedef struct OBJ_STRUCT_PACKED_START {
UINT16   u16SubIndex0;     /* =1 */
UINT16 aEntries[1];        /* 包含0x1A00 */
} OBJ_STRUCT_PACKED_END
TOBJ1C13;
#endif

PROTO TOBJ1C13 sTxPDOassign
#if defined(_DPORT_ECT_) && (_DPORT_ECT_ == 1)
={1,{0x1A00}}
#endif
;
/** @}*/



/*============================================================================
 * 对象 0x6000: INFO_PDIChannel ★ TxPDO数据 ★
 * 从站→主站 反馈: 位置、速度、电流
 * 由 APPL_Application() 周期性更新
 *============================================================================*/
#ifdef _OBJD_
OBJCONST TSDOINFOENTRYDESC    OBJMEM asEntryDesc0x6000[] = {
{ DEFTYPE_UNSIGNED8 , 0x8 , ACCESS_READ },
{ DEFTYPE_REAL32 , 0x20 , ACCESS_READ },                         /* Pos - 当前位置(弧度) */
{ DEFTYPE_REAL32 , 0x20 , ACCESS_READ },                         /* Vel - 当前速度(弧度/秒) */
{ DEFTYPE_REAL32 , 0x20 , ACCESS_READ }};                        /* Iq  - q轴电流(安培) */

OBJCONST UCHAR OBJMEM aName0x6000[] = "INFO_PDIChannel\000"
"Pos\000"
"Vel\000"
"Iq\000\377";
#endif

#ifndef _DPORT_ECT_OBJECTS_H_
typedef struct OBJ_STRUCT_PACKED_START {
UINT16 u16SubIndex0;     /* =3 */
REAL32 Pos;              /* 实际位置 */
REAL32 Vel;              /* 实际速度 */
REAL32 Iq;               /* 实际q轴电流 */
} OBJ_STRUCT_PACKED_END
TOBJ6000;
#endif

PROTO TOBJ6000 INFO_PDIChannel0x6000
#if defined(_DPORT_ECT_) && (_DPORT_ECT_ == 1)
={3,0,0,0}
#endif
;
/** @}*/



/*============================================================================
 * 对象 0x6010: MODE_PDIChannel ★ TxPDO数据 ★
 * 从站→主站 反馈: 当前控制模式
 *============================================================================*/
#ifdef _OBJD_
OBJCONST TSDOINFOENTRYDESC    OBJMEM asEntryDesc0x6010[] = {
{ DEFTYPE_UNSIGNED8 , 0x8 , ACCESS_READ },
{ DEFTYPE_INTEGER32 , 0x20 , ACCESS_READ }};                     /* Mode - 控制模式 */

OBJCONST UCHAR OBJMEM aName0x6010[] = "MODE_PDIChannel\000"
"Mode\000\377";
#endif

#ifndef _DPORT_ECT_OBJECTS_H_
typedef struct OBJ_STRUCT_PACKED_START {
UINT16 u16SubIndex0;     /* =1 */
INT32 Mode;              /* 当前控制模式(1=电流 2=速度 3=位置 4=位置-速度) */
} OBJ_STRUCT_PACKED_END
TOBJ6010;
#endif

PROTO TOBJ6010 MODE_PDIChannel0x6010
#if defined(_DPORT_ECT_) && (_DPORT_ECT_ == 1)
={1,0}
#endif
;
/** @}*/



/*============================================================================
 * 对象 0x7000: LED_PDOChannel ★ RxPDO数据 ★
 * 主站→从站: 远程控制LED
 *============================================================================*/
#ifdef _OBJD_
OBJCONST TSDOINFOENTRYDESC    OBJMEM asEntryDesc0x7000[] = {
{ DEFTYPE_UNSIGNED8 , 0x8 , ACCESS_READ },
{ DEFTYPE_UNSIGNED8 , 0x08 , ACCESS_READ },                      /* LED1 */
{ DEFTYPE_UNSIGNED8 , 0x08 , ACCESS_READ }};                     /* LED2 */

OBJCONST UCHAR OBJMEM aName0x7000[] = "LED_PDOChannel\000"
"LED1\000"
"LED2\000\377";
#endif

#ifndef _DPORT_ECT_OBJECTS_H_
typedef struct OBJ_STRUCT_PACKED_START {
UINT16 u16SubIndex0;     /* =2 */
UINT8 LED1;              /* LED1: 0=灭 非0=亮 */
UINT8 LED2;              /* LED2: 0=灭 非0=亮 */
} OBJ_STRUCT_PACKED_END
TOBJ7000;
#endif

PROTO TOBJ7000 LED_PDOChannel0x7000
#if defined(_DPORT_ECT_) && (_DPORT_ECT_ == 1)
={2,0,0}
#endif
;
/** @}*/



/*============================================================================
 * 对象 0x7010: MODE_PDOChannel ★ RxPDO数据 ★
 * 主站→从站: 设置控制模式
 *============================================================================*/
#ifdef _OBJD_
OBJCONST TSDOINFOENTRYDESC    OBJMEM asEntryDesc0x7010[] = {
{ DEFTYPE_UNSIGNED8 , 0x8 , ACCESS_READ },
{ DEFTYPE_INTEGER32 , 0x20 , ACCESS_READ }};                     /* Set_Mode */

OBJCONST UCHAR OBJMEM aName0x7010[] = "MODE_PDOChannel\000"
"Set_Mode\000\377";
#endif

#ifndef _DPORT_ECT_OBJECTS_H_
typedef struct OBJ_STRUCT_PACKED_START {
UINT16 u16SubIndex0;     /* =1 */
INT32 Set_Mode;          /* 主站设置的模式(1=电流 2=速度 3=位置 4=位置-速度) */
} OBJ_STRUCT_PACKED_END
TOBJ7010;
#endif

PROTO TOBJ7010 MODE_PDOChannel0x7010
#if defined(_DPORT_ECT_) && (_DPORT_ECT_ == 1)
={1,0}
#endif
;
/** @}*/



/*============================================================================
 * 对象 0x7020: INFO_PDOChannel ★ RxPDO数据 ★
 * 主站→从站: 目标位置和速度
 *============================================================================*/
#ifdef _OBJD_
OBJCONST TSDOINFOENTRYDESC    OBJMEM asEntryDesc0x7020[] = {
{ DEFTYPE_UNSIGNED8 , 0x8 , ACCESS_READ },
{ DEFTYPE_REAL32 , 0x20 , ACCESS_READ },                         /* Set_Pos - 目标位置 */
{ DEFTYPE_REAL32 , 0x20 , ACCESS_READ }};                        /* Set_Vel - 目标速度 */

OBJCONST UCHAR OBJMEM aName0x7020[] = "INFO_PDOChannel\000"
"Set_Pos\000"
"Set_Vel\000\377";
#endif

#ifndef _DPORT_ECT_OBJECTS_H_
typedef struct OBJ_STRUCT_PACKED_START {
UINT16 u16SubIndex0;     /* =2 */
REAL32 Set_Pos;          /* 主站设置的目标位置(弧度) */
REAL32 Set_Vel;          /* 主站设置的目标速度(弧度/秒) */
} OBJ_STRUCT_PACKED_END
TOBJ7020;
#endif

PROTO TOBJ7020 INFO_PDOChannel0x7020
#if defined(_DPORT_ECT_) && (_DPORT_ECT_ == 1)
={2,0,0}
#endif
;
/** @}*/



/*============================================================================
 * 对象 0xF000: 模块化设备配置
 *============================================================================*/
#ifdef _OBJD_
OBJCONST TSDOINFOENTRYDESC    OBJMEM asEntryDesc0xF000[] = {
{ DEFTYPE_UNSIGNED8 , 0x8 , ACCESS_READ },
{ DEFTYPE_UNSIGNED16 , 0x10 , ACCESS_READ },
{ DEFTYPE_UNSIGNED16 , 0x10 , ACCESS_READ }};

OBJCONST UCHAR OBJMEM aName0xF000[] = "Modular Device Profile\000"
"Index distance \000"
"Maximum number of modules \000\377";
#endif

#ifndef _DPORT_ECT_OBJECTS_H_
typedef struct OBJ_STRUCT_PACKED_START {
UINT16 u16SubIndex0;
UINT16 IndexDistance;            /* =0x0010 */
UINT16 MaximumNumberOfModules;   /* =0 */
} OBJ_STRUCT_PACKED_END
TOBJF000;
#endif

PROTO TOBJF000 ModularDeviceProfile0xF000
#if defined(_DPORT_ECT_) && (_DPORT_ECT_ == 1)
={2,0x0010,0}
#endif
;
/** @}*/



/**
 * @brief 【对象字典注册表】
 * 将所有自定义对象注册到SSC对象字典，主站通过SDO可读写这些对象
 * 最后一条 {0xFFFF} 是终止标记
 */
#ifdef _OBJD_
TOBJECT    OBJMEM ApplicationObjDic[] = {
{NULL , NULL , 0x1600 , {DEFTYPE_PDOMAPPING , 5 | (OBJCODE_REC << 8)} , asEntryDesc0x1600 , aName0x1600 , &OutputMapping00x1600 , NULL , NULL , 0x0000 },
{NULL , NULL , 0x1A00 , {DEFTYPE_PDOMAPPING , 4 | (OBJCODE_REC << 8)} , asEntryDesc0x1A00 , aName0x1A00 , &InputMapping00x1A00 , NULL , NULL , 0x0000 },
{NULL , NULL , 0x1C12 , {DEFTYPE_UNSIGNED16 , 1 | (OBJCODE_ARR << 8)} , asEntryDesc0x1C12 , aName0x1C12 , &sRxPDOassign , NULL , NULL , 0x0000 },
{NULL , NULL , 0x1C13 , {DEFTYPE_UNSIGNED16 , 1 | (OBJCODE_ARR << 8)} , asEntryDesc0x1C13 , aName0x1C13 , &sTxPDOassign , NULL , NULL , 0x0000 },
{NULL , NULL , 0x6000 , {DEFTYPE_RECORD , 3 | (OBJCODE_REC << 8)} , asEntryDesc0x6000 , aName0x6000 , &INFO_PDIChannel0x6000 , NULL , NULL , 0x0000 },
{NULL , NULL , 0x6010 , {DEFTYPE_RECORD , 1 | (OBJCODE_REC << 8)} , asEntryDesc0x6010 , aName0x6010 , &MODE_PDIChannel0x6010 , NULL , NULL , 0x0000 },
{NULL , NULL , 0x7000 , {DEFTYPE_RECORD , 2 | (OBJCODE_REC << 8)} , asEntryDesc0x7000 , aName0x7000 , &LED_PDOChannel0x7000 , NULL , NULL , 0x0000 },
{NULL , NULL , 0x7010 , {DEFTYPE_RECORD , 1 | (OBJCODE_REC << 8)} , asEntryDesc0x7010 , aName0x7010 , &MODE_PDOChannel0x7010 , NULL , NULL , 0x0000 },
{NULL , NULL , 0x7020 , {DEFTYPE_RECORD , 2 | (OBJCODE_REC << 8)} , asEntryDesc0x7020 , aName0x7020 , &INFO_PDOChannel0x7020 , NULL , NULL , 0x0000 },
{NULL , NULL , 0xF000 , {DEFTYPE_RECORD , 2 | (OBJCODE_REC << 8)} , asEntryDesc0xF000 , aName0xF000 , &ModularDeviceProfile0xF000 , NULL , NULL , 0x0000 },
{NULL,NULL, 0xFFFF, {0, 0}, NULL, NULL, NULL, NULL}};         /* ← 终止标记 */
#endif

#undef PROTO

/** @}*/
#define _DPORT_ECT_OBJECTS_H_
