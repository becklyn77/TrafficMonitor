#pragma once
#include "PdhQuery.h"

//单个磁盘速度计数器的查询。CPdhQuery每个实例只支持一个计数器，
//因此读、写速度各用一个查询对象，这里只是把基类的受保护接口公开出来。
class CPdhDiskSpeedQuery : public CPdhQuery
{
public:
    using CounterValueItem = CPdhQuery::CounterValueItem;

    explicit CPdhDiskSpeedQuery(LPCTSTR fullCounterPath);

    bool Init();
    bool Query(std::vector<CounterValueItem>& values);
};

//获取物理磁盘的读写速度（字节/秒）
class CPdhDiskSpeed
{
public:
    CPdhDiskSpeed();

    // 获取指定物理磁盘的读写速度
    // diskIndex: 0=第一个物理磁盘, 1=第二个...，与CPdhDiskUsage的实例顺序一致
    // 返回值: true=成功, false=失败（首次调用通常失败，需间隔200ms+重试）
    bool GetDiskSpeed(int diskIndex, /*out*/ unsigned long long& read_speed, /*out*/ unsigned long long& write_speed);

    // 获取物理磁盘名称列表（含“_Total”）
    const std::vector<CString>& GetDiskNames() const { return m_disk_names; }

    //根据名称查找一个硬盘的序号，未找到返回-1
    int FindDiskIndex(const std::wstring& disk_name) const;

    // 检查磁盘速度监控是否可用
    bool IsAvailable() const { return m_is_available; }

private:
    // 从计数器实例提取磁盘名称
    void ExtractDiskNames();

    //在计数器结果中按实例名查找数值，未找到返回false
    static bool FindValueByName(const std::vector<CPdhDiskSpeedQuery::CounterValueItem>& values,
                                const std::wstring& name, /*out*/ double& value);

private:
    CPdhDiskSpeedQuery m_read_query;
    CPdhDiskSpeedQuery m_write_query;
    bool m_is_available{ false };
    std::vector<CString> m_disk_names;  // 磁盘名称列表，按PDH返回顺序
};
