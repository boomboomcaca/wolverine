// 下列 ifdef 块是创建使从 DLL 导出更简单的
// 宏的标准方法。此 DLL 中的所有文件都是用命令行上定义的 PCIE_API_EXPORTS
// 符号编译的。在使用此 DLL 的
// 任何其他项目上不应定义此符号。这样，源文件中包含此文件的任何其他项目都会将
// PCIE_API_API 函数视为是从 DLL 导入的，而此 DLL 则将用此宏定义的
// 符号视为是被导出的。

#pragma once

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#endif

#ifdef PCIE_API_EXPORTS
#define PCIE_API extern "C" __declspec(dllexport)
#else
#define PCIE_API extern "C" __declspec(dllimport)
#endif

#define ADAPT 1

#ifdef ADAPT
#define STDCALL __cdecl
#else
#define STDCALL __stdcall
#endif

/***********************************************************************
函数说明:	打开设备
参    数:	ULONG devID,设备编号，0~15,只有一个板卡写0，下同
返    回:	TRUE，正确；FALSE，错误
***********************************************************************/
PCIE_API BOOL STDCALL SBKQ(ULONG devID);

/***********************************************************************
函数说明:	关闭设备
参    数:	ULONG devID,设备编号，0~15，
返    回:	TRUE，正确；FALSE，错误
***********************************************************************/
PCIE_API BOOL STDCALL SBGB(ULONG devID);

/***********************************************************************
函数说明:	设备初始化
返回参数:	ULONG *pdata,暂定依次为3个32位：PCIE宽度，温度，版本号（版本号已由升级FPGA中版本号代替）
***********************************************************************/
PCIE_API ULONG STDCALL SBCSH(float *pdata);

/***********************************************************************
函数说明:	控制各个通道开始/停止工作
参    数:	ULONG devID,设备号
            ULONG chNum，通道号，0表示DDC0，1表示DDC1，2表示DDC通道2，，
            ULONG value, 写0表示使该通道停止工作，写1表示使该通道开始工作，
            在配置该DDC通道的参数前（比如，中频，带宽，单次。连续..)应停止工作
返    回:	TRUE，正确；FALSE，错误
***********************************************************************/
PCIE_API BOOL STDCALL PCIE_WorkCtl(ULONG devID, ULONG chNum, ULONG value);

// 接收数据回调函数定义：
typedef DWORD (*pfnDataRecv)(char *buf, unsigned long Size, unsigned long RemainSize);
// 参数说明：unsigned char* buf:数据缓冲区
// unsigned long Size:每个通道数据长度.
// unsigned long RemainSize:底层缓冲区剩余数据长度

/***********************************************************************
函数说明:	设置数据接收回调函数
参    数:	pfnChunnelDataRecv pfn,回调函数指针
返    回:	无
***********************************************************************/
PCIE_API void STDCALL SetDataRecv(pfnDataRecv *pfn, int count);

/***********************************************************************
函数说明:	读取选定AD通道的溢出标志
参    数:   ULONG devID: 设备号;
            ULONG chNum: 通道号
            PULONG STA: 溢出标志
返    回:	返回FALSE表示清标志失败；返回TRUE表示清标志成功
***********************************************************************/
PCIE_API BOOL STDCALL ADCZTHQ(ULONG devID, ULONG chNum, PULONG STA);

/***********************************************************************
PCIE_API BOOL STDCALL  SZJSQHQ(ULONG nDevID,PULONG CNT)
函数说明:	时钟计数器值获取
参    数:   ULONG devID,设备号;
            PULONG CNT: AD时钟计数值
返    回:	返回FALSE表示读计数失败；返回TRUE表示读计数成功
***********************************************************************/
PCIE_API BOOL STDCALL SZJSQHQ(ULONG devID, PULONG CNT);

/***********************************************************************
函数说明:	DDC通道带宽设置
参    数:   ULONG devID, 设备号
            ULONG chNum，通道号，0表示DDC0，1表示DDC1，2表示DDC通道2，，
            ULONG value, 写0表示80MHz，写1表示40MHz,写2表示20M,写3表示10M，写4表示5MHz，写5表示2.5MHz，
            写6表示2MHz，写7表示1.25MHz，写8表示1MHz，写9表示800KHz，写10表示500KHz，写11表示250KHz，
            写12表示150KHz，写13表示100KHz，写14表示50KHz，写15表示30KHz，写16表示25KHz，写17表示20KHz，
            写18表示15KHz，写19表示10KHz，写20表示6.25KHz，写21表示5KHz，写22表示3KHz，写23表示2KHz，写24表示1KHz
返    回:	TRUE，正确；FALSE，错误
***********************************************************************/
PCIE_API BOOL STDCALL PCIE_BandWidth(ULONG devID, ULONG chNum, ULONG value);

/***********************************************************************
函数说明:	设置DDC中心频率
参    数:   ULONG devID, 设备号
            ULONG chNum，通道号，0表示DDC0，1表示DDC1，2表示DDC通道2，
            ULONG value, 工作频率值(单位: Hz);。
返    回:	TRUE，正确；FALSE，错误
***********************************************************************/
PCIE_API BOOL STDCALL PCIE_DDCZPSZ(ULONG devID, ULONG chNum, LONG value);

/***********************************************************************
函数说明:	射频控制码设置(只在点频模式起作用)
参    数:	ULONG devID,设备号；
            ULONG chNum，通道号，0表示DDC0，1表示DDC1，2表示DDC通道2，
            ULONG RFNumber,射频模块号，0表示第一个，1表示第二个
            int *RFCtlCode，射频控制码，
            int CtlCodeBit，射频控制码有效Bit数,不超过128bit
            int antCode, 天线码（低16位有效）
返    回:	TRUE，正确；FALSE，错误
***********************************************************************/
PCIE_API BOOL STDCALL PCIE_RFControlCode(ULONG devID, ULONG chNum, ULONG RFNumber, int *RFCtlCode, int CtlCodeBit, int antCode);

/***********************************************************************
函数说明:	板卡复位，一般在设备初始化之后，采集初始化之前使用。
参    数:   ULONG devID,设备号
返    回:	TRUE，正确；FALSE，错误
***********************************************************************/
PCIE_API BOOL STDCALL PCIE_BoardReset(ULONG devID);

/***********************************************************************
函数说明:	IQ长度设置
参    数:	ULONG devID,设备号；
            ULONG chNum，通道号
            USHORT IQLength，IQ长度
返    回:	TRUE，正确；FALSE，错误
***********************************************************************/
PCIE_API BOOL STDCALL PCIE_IQLengthSet(ULONG devID, ULONG chNum, UINT IQLength);

/***********************************************************************
函数说明:	设置单次测向还是连续测向
参    数:	ULONG devID,设备号，
            ULONG chNum，设置通道
            ULONG value,0表示单次测向，1表示连续测向
返    回:	TRUE，正确；FALSE，错误
***********************************************************************/
PCIE_API BOOL STDCALL PCIE_CX_MODE(ULONG devID, ULONG chNum, ULONG value);

/***********************************************************************
函数说明:	设置在每个扫频带宽前丢掉的点数
参    数:   ULONG devID,设备号，
            ULONG value,需丢掉的点数。
返    回:	TRUE，正确；FALSE，错误
***********************************************************************/
PCIE_API BOOL STDCALL ReducePoints(ULONG devID, ULONG value);

/***********************************************************************
函数说明:	设置ADC幅度门限
参    数:   ULONG devID,设备号，
            ULONG value,门限值
返    回:	TRUE，正确；FALSE，错误
***********************************************************************/
PCIE_API BOOL STDCALL PCIE_MX_SET(ULONG devID, ULONG value);

/***********************************************************************
函数说明:	设置IQ/FFT数据采集
参    数:	ULONG devID,设备号，
            ULONG chNum,通道号
            ULONG value,0表示设置传输IQ数据，1表示设置传输FFT数据
返    回:	TRUE，正确；FALSE，错误
***********************************************************************/
PCIE_API BOOL STDCALL PCIE_IQ_FFT_SWITCH(ULONG devID, ULONG chNum, ULONG value);

/**********************************************************************
函数说明：  设置扫频模式（扫频模式由FPGA控制射频，非扫频模式由上位机控制射频）
参    数：  ULONG chNum 设置的通道号
            ULONG value 设置模式，0-扫频模式，1-单频模式,2TDOA(仅支持通道0，9)
返    回：  是否设置成功
***********************************************************************/
PCIE_API BOOL STDCALL PCIE_SetRFPScanMode(ULONG chNum, ULONG value);

/*********************************************************************
函数说明：	控制发送线程唤醒与挂起
参    数：	ULONG chNum, 要发送通道的发送线程，
            int value, 1-唤醒，0-挂起
返    回：	是否操作成功
**********************************************************************/
PCIE_API BOOL STDCALL PCIE_ThreadCtl(ULONG chNum, int value);

/*********************************************************************
函数说明：	设置扫频模式下射频控制码
参    数：	ULONG chNum, 通道号
            ULONG **rfCodes, n*4的二位数组射频控制码，
            ULONG *antCodes, 天线码指针
            ULONG count, 每组个数
            ULONG codeLen， 射频控制码长度
            int* upside, 倒谱列表
            int  TunPeriod:  以1us为单位,射频模块切换稳定时间
返    回：	是否设置成功
**********************************************************************/
PCIE_API BOOL STDCALL PCIE_SetScanCodes_v2(ULONG chNum, const ULONG **rfCodes, ULONG *antCodes, ULONG count, ULONG codeLen, const int *upside, int TunPeriod);

/*********************************************************************
函数说明：	设置扫频模式下射频控制码和天线码索引
参    数：	ULONG chNum, 通道号
            ULONG *rfCodes, 射频控制码，
            ULONG *antCodes, 天线码指针
            int antGroupCount, 天线码组数（一个大包为一组）
            ULONG count, 每组个数
            ULONG codeLen， 射频控制码长度
            ULONG upside, 倒频起始射频码个数
            int  TunPeriod : 以1us为单位, 射频模块切换稳定时间
返    回：	是否设置成功
/**********************************************************************/
PCIE_API BOOL STDCALL PCIE_SetScanCodes(ULONG chNum, ULONG *rfCodes, ULONG *antCodes, int antGroupCount, ULONG count, ULONG codeLen, ULONG upside, int TunPeriod);
/// <summary>
/// 设置扫频模式下射频控制码和天线码索引
/// </summary>
/// <param name="chNum">通道号</param>
/// <param name="rflodes">n*4的二位数组射频控制码，每组中前两个ULONG为rf1的射频码，后两个ULONG为rf2的射频码</param>
/// <param name="antlodes">天线码指针</param>
/// <param name="count">每组个数</param>
/// <param name="rf1odelen">射频1控制码长度</param>
/// <param name="rf2lodelen">射频2控制码长度</param>
/// <param name="upside">倒谱列表</param>
/// <param name="TunPeriod">以1us为单位,射频模块切换稳定时间</param>
/// <returns></returns>
PCIE_API BOOL STDCALL PCIE_SetScanCodes_v3(ULONG chNum, const ULONG **rfCodes, ULONG *antCodes, ULONG count, ULONG rf1codeLen, ULONG rf2codeLen, const int *upside, int TunPeriod);

/*********************************************************************
函数说明：	校准电平值
参    数：	ULONG chNum, 通道号
            float level, 减去的电平值，
返    回：	是否设置成功
**********************************************************************/
PCIE_API BOOL STDCALL PCIE_CalibrationLevel(ULONG chNum, float level);

/*********************************************************************
函数说明：	设置中断长度
参    数：	int chNum, 通道号
            ULONG length, 长度（单位/包，包=频点数据）
返    回：	成功返回true， 失败返回false
**********************************************************************/
PCIE_API BOOL STDCALL PCIE_SetInterruptLength(int chNum, ULONG length);

typedef DWORD (*SaveOverCallback)(void);

/// <summary>
/// 将一段数据存储为文件
/// </summary>
/// <param name="chNum">通道号</param>
/// <param name="fileName">文件名</param>
/// <param name="length">文件长度</param>
/// <param name="pfn">存储完成回调函数</param>
/// <returns></returns>
PCIE_API BOOL STDCALL PCIE_SaveFile(int chNum, const char *fileName, ULONG length, SaveOverCallback pfn);

/***********************************************************************
函数说明:	设置单个通道数据接收回调函数（2022.2.23）
参    数:	int chNum, 通道号
            pfnChunnelDataRecv pfn,回调函数指针
返    回:	无
***********************************************************************/
PCIE_API void STDCALL SetChDataRecv(int chNum, pfnDataRecv pfn);

/*********************************************************************
2022.2.22新增
函数说明：	设置TDOA组数
参    数：	int chNum, 通道号
返    回：	成功返回true， 失败返回false
**********************************************************************/
PCIE_API BOOL STDCALL PCIE_SetTdoaCount(int chNum, ULONG Tcount);

/*********************************************************************
2023.9.8新增
函数说明：	设置点频IQ切刀（点频FFT/TDOA设置一刀，都要调用该接口）
参    数：	int chNum, 通道号
        ：	const int* anteCode 天线码列表
        ：	enNumber 天线码刀数
        :	ULONG Points 扣点
返    回：	成功返回true， 失败返回false
**********************************************************************/
PCIE_API BOOL STDCALL PCIE_SetAnteEnabled(int chNum, const int *anteCode, ULONG enNumber, ULONG Points);
