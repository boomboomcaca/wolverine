/*
 * z702bx.h
 *
 *  Created on: 2023年1月6日
 *      Author: zbyx
 */

#ifndef SRC_Z702DX_H_
#define SRC_Z702DX_H_

#include <stdint.h>
#include <functional>
/**
 * 接收数据回调函数
 * @param_1: 返回数据通道号
 * @param_2: 返回数据地址
 * @param_3: 返回数据长度（单位：字节）
 * @param_4: 返回数据是否被覆盖，true-被覆盖， false-没有被覆盖
 * @return: 向动态库返回读取长度
 */
typedef std::function<int(int, void*, int, bool)> Datacallback;
typedef int (*FUNCDATACALLBACK)(int, void*, int, bool);

extern "C" {
//#endif

void initDevManager();
void destoryDevManager();

/**
 * 打开设备
 * @devName: [in]设备名（更具设备名实例化对应对象）
 * @return: [out]返回句柄
 */
int zxOpenDev(const char *devName);
/**
 * 关闭设备
 * @fd: [in]句柄
 */
void zxCloseDev(int fd);
/**
 * 重置设备
 * @fd: [in]句柄
 * @return: [out]返回重置是否成功
 */
bool zxResetDev(int fd);
/**
 * 启动多通道
 * @fd: [in]句柄
 * @chset: [in]启动通道集合（每一个bit代表一个通道，bit位为1表示通道启动，为0表示不操作）
 * @return： [out]返回是否启动成功
 */
bool zxStartChs(int fd, int chset);
/**
 * 启动单通道
 * @fd: [in]句柄
 * @chId: [in]要启动的通道号
 * @return: [out]返回是否启动成功
 */
bool zxStartCh(int fd, int chId);
/**
 * 停止多通道
 * @fd: [in]句柄
 * @chset: [in]停止通道集合（每一个bit代表一个通道，bit位为1表示停止通道，为0表示不操作）
 * @return： [out]返回是否停止成功
 */
bool zxStopChs(int fd, int chset);
/**
 * 停止单通道
 * @fd: [in]句柄
 * @chId: [in]要停止的通道号
 * @return: [out]返回是否停止成功
 */
bool zxStopCh(int fd, int chId);
/**
 * 设置回调函数
 * @fd: [in]句柄
 * @chId: [in]设置回调函数的通道号
 * @callback: [in]回调函数
 * @return: [out]设置回调函数是否成功
 */
bool zxSetDataCallback(int fd, int chId, Datacallback callback);
bool zxSetDataCallbackCFunc(int fd, int chId, FUNCDATACALLBACK func);
/**
 * 读取温度
 * @fd: [in]句柄
 * @return: [out]返回温度值（摄氏度）
 */
int zxReadTemperature(int fd);
/**
 * 读取内核电压
 */
int zxReadV(int fd);
/**
 * 读取辅助电压
 */
int zxReadVv(int fd);

/*
 * 设置带宽
 * @fd: [in]句柄
 * @chId: [in]通道号
 * @bandwidth: [in]带宽（单位Hz),
 * 支持带宽 {80000000, 40000000, 20000000, 10000000, 5000000, 2500000,
 2000000, 1250000, 1000000, 800000, 500000, 300000, 250000, 200000, 150000, 120000, 100000,
 50000, 30000, 20000, 15000, 10000, 5000, 4000, 3200, 2500, 1000};
 对应的采样率 {1024000000, 51200000, 25600000, 12800000, 6400000, 3200000, 2560000,
 1600000, 1280000, 1024000, 640000, 384000, 320000, 256000, 192000, 153600, 128000, 64000, 38400,
 25600, 19200, 12800, 6400, 5120, 4096, 3200, 1280};
 * @return: [out]返回是否设置成功
 */
bool zxSetBandwidth(int fd, int chId, uint32_t bandwidth);
/**
 * 设置中心频率
 * @fd: [in]句柄
 * @chId: [in]通道号
 * @freq: [in]中心频率（单位Hz)
 * @return: [out]返回是否设置成功
 */
bool zxSetCenterFrequency(int fd, int chId, uint32_t freq);
/**
 * 设置传输模式
 * @fd: [in]句柄
 * @chId: [in]通道号
 * @mode: [in]传输模式
 * 0-单次
 * 1-连续
 * @return: [out]返回是否设置成功
 */
bool zxSetTransportMode(int fd, int chId, int mode);
/**
 * 设置数据类型
 * @fd: [in]句柄
 * @chId: [in]通道号
 * @type: [in]数据类型
 * 0-IQ，
 * 1-FFT
 * @return: [out]返回是否设置成功
 */
bool zxSetDataType(int fd, int chId, int type);
/**
 * 设置IQ/FFT点数
 * @fd: [in]句柄
 * @chId: [in]通道号
 * @cnt: [in]IQ/FFT点数
 * @return: [out]返回是否设置成功
 */
bool zxSetPointCount(int fd, int chId, uint16_t cnt);
/**
 * 设置工作模式
 * @fd: [in]句柄
 * @chId: [in]通道号
 * @mode: [in]工作模式
 * 0-MointorSingle(监测点频率),
 * 1-MointorScan(监测点频率),
 * 2-TDOA(时标)
 * 3 -DirectionSingle(测向点频)
 * @return: [out]返回是否设置成功
 */
bool zxSetWorkMode(int fd, int chId, int mode);
/**
 * 设置扫频码列表
 * @fd: [in]句柄
 * @chId: [in]通道号
 * @rfcodes: [in]射频码列表（不可为NULL，以能装下射频码的最小int个数为一个射频码，如74bit射频码就以3个int为一个射频码）
 * @freq : [int]中心频率
 * @antes: [in]天线码列表(可为NULL，表示用之前设置的天线接收信号)
 * @upsides: [in]倒谱列表（和射频码对应，1为倒谱，0为不倒谱，可为NULL,表示不倒谱）
 * @count: [in]数量
 * @codelen: [in]每个射频码的长度（长度1-128bit）
 * @delay: [in]射频频点切换延时（单位:us）
 * @return: [out]返回是否设置成功
 */
bool zxSetScanCodes(int fd, int chId, const int *rfcodes, /*const int *freq, */const int *antes, const char *upsides, int count, int codelen, uint32_t delay);

bool zxSetscanCode(int fd, int chid, const int *rfcode,  /*int freq, */int ante,  char upside, int codelen, int index, int offset);
bool zxSetscancount(int fd, int chid,int count);
/*
 * 设置天线码列表
 * @fd: [in]句柄
 * @rfId: [in]天线号
 * @antes: [in]天线码列表
 * @count: [in]天线码数量（监测模式只使用第一个天线）
 * @return: [out]返回设置天线码是否成功
 */
bool zxSetAntes(int fd, int anteId, const int *antes, int count);
/**
 * 发送射频控制码
 * @fd: [in]句柄
 * @rfId: [in]射频号
 * @codes: [in]射频码
 * @codelen: 射频码有效位
 * @return: [out]返回设置是否成功
 */
bool zxSendRFControlCode(int fd, int rfId, const int *codes, int codelen);

/**
 * 设置点频校准值
 * @fd: [in]句柄
 * @chId: [in]要设置的通道号
 * @level: [in]校准值（即减去的值）
 * @return: [out]返回是否设置成功
 */
bool zxCalibrationLevel(int fd, int chId, float level);
/**
 * 选择FFT数据的窗函数
 * @fd: [in]句柄
 * @chId: [in]通道号
 * @windowIndex: [in]窗函数索引
 * 0-BLACKMAN,
 * 1-HANNING,
 * 2-HAMMING,
 * 3-RECTAGULAR
 * @return: [out]返回是否设置成功
 */
bool zxSelectWindow(int fd, int chId, int windowIndex);
/**
 * 设置脉冲门限
 * @fd: [in]句柄
 * @chId: [in]只有通道2才能设置脉冲门限
 * @threshold: [in]脉冲门限 = I^2 + Q^2
 * @return: [out]返回是否设置成功
 */
bool zxSetPulsethreshold(int fd, int chId, uint32_t threshold);

/**
 * 设置射频稳定延时
 * @delay: 射频稳定时间,单位微秒
 */
bool zxSetdelay(int fd, int delay);
/**
 * 检波
 * @detector_type： 检波方式 0-峰值检波， 1-均值检波， 2-最小值检波
 * @detector_us: 检波时间，单位：us
 */
bool zxSetDetector(int fd, int chId, int detector_type,int detector_us);
/**
 * 设置点频倒谱
 * @value： 倒谱标志， 0-不倒谱，1-倒谱
 */
bool zxSetIsUpside(int fd, int chId, int value);
/**
 * 获取射温度
 * @fd: 设备号
 * @rfid: 射频模块号
 * @cmd: 查询命令
 * @cmdlen: 查询指令有效位数
 * @result:返回结果，返回结果为射频模块原始值，需要参照射频模块文档解析
 * @return: 返回有效位数，低44位有效
 */
int zxGetRFStatus(int fd, int rfid, uint64_t& result);
/**
 * 设置天线码列表
 * @fd: 设备号
 * @anteId: 天线号
 * @chid:通道号
 * @antes: 天线码列表
 * @antecount: 天线码数量（切刀次数）
 * @retrun: 是否设置成功
 */
bool zxSetAnteList(int fd, int anteId, int chid, const int* antes, int anteCount);
/**
 * 设置丢掉点数（测向模式有效）
 * @devId: 设备号
 * @chId: 通道号
 * @count: 丢掉的点数
 * @return: 是否设置成功
 */

bool zxSetChReducePoints(int fd, int chId, uint32_t count);
/**
 * 设置TDOA模式每秒帧数
 * @devId: 设备号
 * @chId: 通道号，只支持通道0（监测通道）
 * @count: 每秒帧数，仅支持1,2,4,6,8,10,16,32
 */
bool zxSetTdoaCount(int fd,int chId,uint32_t count);
/**
 * DDR自检 0失败 1成功
 */
int zxDDR(int fd);
}
#endif /* SRC_Z702DX_H_ */
