#include "stdafx.h"
#include "DiskSpeed.h"
#include <algorithm>

CPdhDiskSpeedQuery::CPdhDiskSpeedQuery(LPCTSTR fullCounterPath)
    : CPdhQuery(fullCounterPath)
{
}

bool CPdhDiskSpeedQuery::Init()
{
    return Initialize();
}

bool CPdhDiskSpeedQuery::Query(std::vector<CounterValueItem>& values)
{
    return QueryValues(values);
}

CPdhDiskSpeed::CPdhDiskSpeed()
    : m_read_query(_T("\\PhysicalDisk(*)\\Disk Read Bytes/sec"))
    , m_write_query(_T("\\PhysicalDisk(*)\\Disk Write Bytes/sec"))
{
    //读写两个计数器都可用才算可用，避免只显示其中一个方向的速度
    m_is_available = m_read_query.Init() && m_write_query.Init();
    if (m_is_available)
    {
        // 预热：触发PDH内部初始化（首次QueryValues会填充实例列表）
        std::vector<CPdhDiskSpeedQuery::CounterValueItem> dummy;
        m_read_query.Query(dummy);
        m_write_query.Query(dummy);
        ExtractDiskNames();
    }
}

void CPdhDiskSpeed::ExtractDiskNames()
{
    m_disk_names.clear();
    std::vector<CPdhDiskSpeedQuery::CounterValueItem> values;

    if (!m_read_query.Query(values))
        return;

    for (const auto& item : values)
    {
        m_disk_names.push_back(CString(item.name.c_str()));
    }
}

int CPdhDiskSpeed::FindDiskIndex(const std::wstring& disk_name) const
{
    for (int i = 0; i < static_cast<int>(m_disk_names.size()); i++)
    {
        if (disk_name == m_disk_names[i].GetString())
            return i;
    }
    return -1;
}

bool CPdhDiskSpeed::FindValueByName(const std::vector<CPdhDiskSpeedQuery::CounterValueItem>& values,
                                    const std::wstring& name, double& value)
{
    for (const auto& item : values)
    {
        if (name == item.name)
        {
            value = item.value;
            return true;
        }
    }
    return false;
}

bool CPdhDiskSpeed::GetDiskSpeed(int diskIndex, unsigned long long& read_speed, unsigned long long& write_speed)
{
    read_speed = 0;
    write_speed = 0;
    if (!m_is_available)
        return false;

    if (diskIndex < 0 || diskIndex >= static_cast<int>(m_disk_names.size()))
        return false;

    std::vector<CPdhDiskSpeedQuery::CounterValueItem> read_values;
    std::vector<CPdhDiskSpeedQuery::CounterValueItem> write_values;
    if (!m_read_query.Query(read_values) || !m_write_query.Query(write_values))
        return false;

    //按实例名匹配而不是按下标，避免读写两次查询的实例顺序不一致时张冠李戴
    const std::wstring disk_name{ m_disk_names[diskIndex].GetString() };
    double read_value{};
    double write_value{};
    if (!FindValueByName(read_values, disk_name, read_value)
        || !FindValueByName(write_values, disk_name, write_value))
        return false;

    //PDH在采样间隔不足或计数器异常时可能返回负值
    read_speed = static_cast<unsigned long long>((std::max)(0.0, read_value));
    write_speed = static_cast<unsigned long long>((std::max)(0.0, write_value));
    return true;
}
