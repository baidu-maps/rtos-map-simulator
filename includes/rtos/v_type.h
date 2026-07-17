#ifndef MAPSDK_BASE_RTOS_VTYPE_H
#define MAPSDK_BASE_RTOS_VTYPE_H

#include <stdint.h>

//    定义内联关键字
#define INLINE inline
#define VINLINE inline

// 函数类型预定义
#define VPtr

/////////////////////////////// 类型定义//////////////////////////////

// 定义虚拟平台的 常用数值

// 1.布尔型
typedef int VBool; // 占用4字节，布尔型。    <V_TRUE 或 V_FALSE>

// 1.1 布尔型数值
#define V_TRUE 1  // 布尔型:    真。
#define V_FALSE 0 // 布尔型:    假，。

// 2.空指针
#define V_NULL 0x0000 // 空。

// 3. 整型
typedef short VShort; // 占用2字节，16位整型。    <-32,768 to 32,767>
typedef int VInt;     // 占用4字节，32位整型。    <-2,147,483,648 to 2,147,483,647>
typedef int VLong;    // 占用4字节，32位整型。    <–2,147,483,648 to 2,147,483,647>

typedef void VVoid; // 占用4字节,空数据类型

typedef unsigned short VUShort; // 占用2字节，16位无符号整型。<0 to 65,535>
typedef unsigned int VUInt;     // 占用4字节，32位无符号整型。<0 to 4,294,967,295>
typedef unsigned int VULong;    // 占用4字节，32位无符号整型。<0 to 4,294,967,295>

typedef unsigned short VWord; // 占用2字节，16位无符号整型。<0 to 65,535>
typedef unsigned long VDWord; // 占用4字节，32位无符号整型。<0 to 4,294,967,295>
// 3.1 定义64位扩展数据类型
typedef long long VLongLong;
typedef unsigned long long VULongLong;

// 4. 符点型
typedef float VReal32;  // 占用4字节，浮点型。        <3.4E +/- 38 (7 digits)>
typedef double VReal64; // 占用8字节，双精度浮点型。    <1.7E +/- 308 (15 digits)>
typedef VReal32 VReal;  // 占用4字节，浮点型。
typedef float VFloat;   // 占用4字节，浮点型。        <3.4E +/- 38 (7 digits)>
typedef double VDouble; // 占用8字节，双精度浮点型。    <1.7E +/- 308 (15 digits)>

// 5. 字节型
typedef unsigned char VByte; // 占用1字节。            <0 to 255>
// typedef VByte*            LPVByte;
typedef char VChar; // 占用1字节。            <-127 to 127 >
typedef signed char VCChar;
typedef VUShort VWChar; // 平台无关的宽字符

// 6. 平台相关的字符型( V 规定所有字符和当前的系统环境相一致 )
#if defined(_UNICODE)
typedef unsigned short VVChar; // 占用2字节，无符号字符型。<0 to 65,535>
#else
typedef char VVChar; // 占用1字节，无符号字符型。<0 to 255>
#endif //_UNICODE

typedef const VVChar VCVChar; // 平台相关的字符常量型

// typedef VByte VPtr           *LPVByte;
typedef VChar VPtr           *LPVChar;    // 字符型指针(占用4字节).
typedef const VChar VPtr *LPVCChar; // 字符型常量指针(占用4字节)(不可修改).
typedef VWChar VPtr          *LPVWChar;    // 宽字符型指针(占用4字节).
typedef const VWChar VPtr    *LPVCWChar;    // 宽字符型常量指针(占用4字节)(不可修改).
typedef VVChar VPtr          *LPVVChar;    // 平台相关的字符型常量指针
// typedef const VVChar VPtr    *LPVCVChar;    // 平台相关的字符型指针

// typedef VShort VPtr *LPVShort;
// typedef VUShort VPtr *LPVUShort;
// typedef VLong VPtr *LPVLong;
// typedef VULong VPtr *LPVULong;
// typedef VInt VPtr *LPVInt;
typedef VUInt VPtr *LPVUInt;
// typedef VFloat VPtr *LPVFloat;
// typedef VDouble VPtr *LPVDouble;

typedef VVoid VPtr *LPVVoid;
// typedef VWord VPtr *LPVWord;
// typedef VDWord VPtr *LPVDWord;

// 7. 句柄
// 7.1 常用资源
typedef void *VHandle;   // 句柄类型。
typedef void *VPosition; // 位置类型。
typedef void *LPVVoid;   // 任意类型。
// typedef void *VHINSTANCE; // 进程的句柄
// typedef void *VHMoudle;   // 进程的句柄

// // 7.2 绘图句柄
// typedef void *VHDC; // 绘图设备资源句柄

// // 7.3 存储设备句柄
// typedef void *VHFile; // 文件句柄    duanyongjian

// 7.4 网络通信SOCKET
typedef VUInt VSocket; // SOCKET

// typedef VDouble VFFormat;

typedef int64_t LONG_INT;
typedef long VErr_t;

/*
定义基本数据类型的数据极限值
*/
#define VChar_BIT 8       /* number of bits in a char */
#define VSChar_MIN (-128) /* minimum signed char value */
#define VSChar_MAX 127    /* maximum signed char value */
#define VUChar_MIN 0      /* minimum unsigned char value */
#define VUChar_MAX 0xFF   /* maximum unsigned char value */

#ifndef _V_CHAR_UNSIGNED
#define VChar_MIN VSChar_MIN /* mimimum char value */
#define VChar_MAX VSChar_MAX /* maximum char value */
#else
#define VChar_MIN VUChar_MIN /* mimimum char value */
#define VChar_MIN VUChar_MAX /* maximum char value */
#endif                       /* _V_CHAR_UNSIGNED */

#define VShort_MIN (-32768)          /* minimum (signed) short value */
#define VShort_MAX 32767             /* maximum (signed) short value */
#define VUShort_MIN 0                /* minimum unsigned short value */
#define VUShort_MAX 0xFFFF           /* maximum unsigned short value */
#define VInt_MIN (-2147483647 - 1)   /* minimum (signed) int value */
#define VInt_MAX 2147483647          /* maximum (signed) int value */
#define VUInt_MIN 0                  /* minimum unsigned int value */
#define VUInt_MAX 0xFFFFFFFF         /* maximum unsigned int value */
#define VLong_MIN (-2147483647L - 1) /* minimum (signed) long value */
#define VLong_MAX 2147483647L        /* maximum (signed) long value */
#define VULong_Min 0                 /* minimum unsigned long value */
#define VULong_MAX 0xFFFFFFFFUL      /* maximum unsigned long value */

// 定义Linux平台的 数据类型处理宏
#define V_LOWORD(l) ((VWord)(l))                            // 得到低字
#define V_HIWORD(l) ((VWord)(((VDWord)(l) >> 16) & 0xFFFF)) // 高字低字

#define V_MAKEULONGLONG(hi_ul, lo_ul) ((((VULongLong)(hi_ul)) << 32) | (lo_ul)) // 组合64位无符号整型
#define V_HIULONG(ull) ((VULong)((ull) >> 32))                                  // 得到高32位无符号整型
#define V_LOULONG(ull) ((VULong)((ull) & 0xFFFFFFFF))                           // 得到低32位无符号整型

/**
 * 类型转换宏
 */
#define TOVINT static_cast<VInt>
#define TOVUINT static_cast<VUInt>
#define TOVLONG static_cast<VLong>
#define TOVULONG static_cast<VULong>
#define TOVSHORT static_cast<VShort>
#define TOVUSHORT static_cast<VUShort>
#define TOVBYTE static_cast<VByte>
#define TOVCHAR static_cast<VChar>
#define TOVDWORD static_cast<VDWord>
#define TOVFLOAT static_cast<VFloat>

#endif // MAPSDK_BASE_RTOS_VTYPE_H
