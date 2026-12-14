// 这是主 DLL 文件。

#include "stdafx.h"

#include "OpenHardwareMonitorImp.h"
#include <vector>
#include <fstream>
#include <sstream>
#include <ctime>
#include <iomanip>

namespace OpenHardwareMonitorApi
{
    static std::wstring error_message;

    // 日志级别：0=关闭，1=Error，2=Debug
    static int g_log_level = 2;  // 默认Debug级别

    // 设置日志级别（静态函数）
    static void SetLogLevelStatic(int level)
    {
        g_log_level = level;
    }

    // 简单的日志函数，写入到 OpenHardwareMonitorApi.log
    static void WriteLog(const std::wstring& msg, int level = 2)
    {
        if (level > g_log_level) return;  // 低于设定级别的日志不输出

        try
        {
            // 获取当前时间
            auto now = std::time(nullptr);
            auto tm = *std::localtime(&now);
            std::wostringstream oss;
            oss << std::put_time(&tm, L"%Y-%m-%d %H:%M:%S") << L" ";

            if (level == 1)
                oss << L"[ERROR] ";
            else if (level == 2)
                oss << L"[DEBUG] ";

            oss << msg << L"\r\n";

            // 写入日志文件（追加模式）
            std::wofstream logFile(L"OpenHardwareMonitorApi.log", std::ios::app);
            if (logFile.is_open())
            {
                logFile << oss.str();
            }
        }
        catch (...)
        {
            // 日志写入失败，静默处理
        }
    }

    //将CRL的String类型转换成C++的std::wstring类型
    static std::wstring ClrStringToStdWstring(System::String^ str)
    {
        if (str == nullptr)
        {
            return std::wstring();
        }
        else
        {
            const wchar_t* chars = (const wchar_t*)(Runtime::InteropServices::Marshal::StringToHGlobalUni(str)).ToPointer();
            std::wstring os = chars;
            Runtime::InteropServices::Marshal::FreeHGlobal(IntPtr((void*)chars));
            return os;
        }
    }


    std::shared_ptr<IOpenHardwareMonitor> CreateInstance()
    {
        std::shared_ptr<IOpenHardwareMonitor> pMonitor;
        try
        {
            MonitorGlobal::Instance()->Init();
            pMonitor = std::make_shared<COpenHardwareMonitor>();
        }
        catch (System::Exception^ e)
        {
            error_message = ClrStringToStdWstring(e->Message);
        }
        return pMonitor;
    }

    std::wstring GetErrorMessage()
    {
        return error_message;
    }

    float COpenHardwareMonitor::CpuTemperature()
    {
        return m_cpu_temperature;
    }

    float COpenHardwareMonitor::GpuTemperature()
    {
        if (m_gpu_nvidia_temperature >= 0)
            return m_gpu_nvidia_temperature;
        else if (m_gpu_ati_temperature >= 0)
            return m_gpu_ati_temperature;
        else
            return m_gpu_intel_temperature;
    }

    float COpenHardwareMonitor::HDDTemperature()
    {
        return m_hdd_temperature;
    }

    float COpenHardwareMonitor::MainboardTemperature()
    {
        return m_main_board_temperature;
    }

    float COpenHardwareMonitor::GpuUsage()
    {
        if (m_gpu_nvidia_usage >= 0)
            return m_gpu_nvidia_usage;
        else if (m_gpu_ati_usage >= 0)
            return m_gpu_ati_usage;
        else
            return m_gpu_intel_usage;
    }

    float COpenHardwareMonitor::CpuFreq()
    {
            return m_cpu_freq;
    }

    float COpenHardwareMonitor::CpuUsage()
    {
        return m_cpu_usage;
    }

    float COpenHardwareMonitor::CpuPower()
    {
        return m_cpu_power;
    }

    float COpenHardwareMonitor::GpuPower()
    {
        return m_gpu_power;
    }

    const std::map<std::wstring, float>& COpenHardwareMonitor::AllHDDTemperature()
    {
        return m_all_hdd_temperature;
    }

    const std::map<std::wstring, float>& COpenHardwareMonitor::AllCpuTemperature()
    {
        return m_all_cpu_temperature;
    }

    const std::map<std::wstring, float>& COpenHardwareMonitor::AllHDDUsage()
    {
        return m_all_hdd_usage;
    }

    void COpenHardwareMonitor::SetCpuEnable(bool enable)
    {
        MonitorGlobal::Instance()->computer->IsCpuEnabled = enable;
    }

    void COpenHardwareMonitor::SetGpuEnable(bool enable)
    {
        MonitorGlobal::Instance()->computer->IsGpuEnabled = enable;
    }

    void COpenHardwareMonitor::SetHddEnable(bool enable)
    {
        MonitorGlobal::Instance()->computer->IsStorageEnabled = enable;
    }

    void COpenHardwareMonitor::SetMainboardEnable(bool enable)
    {
        MonitorGlobal::Instance()->computer->IsMotherboardEnabled = enable;
    }

    void COpenHardwareMonitor::ReinitializeSensors()
    {
        WriteLog(L"ReinitializeSensors called", 1);
        // 关闭并重新打开计算机，强制重新初始化所有传感器
        // 用于修复 AMD Ryzen SMU 传感器返回 0 的问题
        try
        {
            MonitorGlobal::Instance()->computer->Close();
            WriteLog(L"Computer closed", 1);
            MonitorGlobal::Instance()->computer->Open();
            WriteLog(L"Computer reopened", 1);

            // 清除功率缓存和连续0计数，强制重新读取
            m_cpu_power = -1;
            m_gpu_power = -1;
            m_cpu_power_last_valid = -1;
            m_gpu_power_last_valid = -1;
            m_cpu_power_zero_count = 0;
            m_gpu_power_zero_count = 0;
            WriteLog(L"Power cache and zero counts cleared", 1);

            // 立即读取一次硬件信息
            GetHardwareInfo();
            WriteLog(L"GetHardwareInfo called, CPU power=" + std::to_wstring(m_cpu_power) + L"W, GPU power=" + std::to_wstring(m_gpu_power) + L"W", 1);
        }
        catch (System::Exception^ e)
        {
            error_message = ClrStringToStdWstring(e->Message);
            WriteLog(L"Exception: " + error_message, 1);
        }
    }

    void COpenHardwareMonitor::SetLogLevel(int level)
    {
        SetLogLevelStatic(level);  // 调用静态函数
    }

    bool COpenHardwareMonitor::GetCPUFreq(IHardware^ hardware, float& freq) {
        for (int i = 0; i < hardware->Sensors->Length; i++)
        {
            if (hardware->Sensors[i]->SensorType == SensorType::Clock)
            {
                String^ name = hardware->Sensors[i]->Name;
                if (name != L"Bus Speed")
                    m_all_cpu_clock[ClrStringToStdWstring(name)] = Convert::ToDouble(hardware->Sensors[i]->Value);
            }
        }
        float sum{};
        for (auto i : m_all_cpu_clock)
            sum += i.second;
        freq = sum / m_all_cpu_clock.size() / 1000.0;
        return true;
    }

    bool COpenHardwareMonitor::GetCpuUsage(IHardware^ hardware, float& cpu_usage)
    {
        for (int i = 0; i < hardware->Sensors->Length; i++)
        {
            if (hardware->Sensors[i]->SensorType == SensorType::Load)
            {
                String^ name = hardware->Sensors[i]->Name;
                if (name != L"CPU Total")
                {
                    cpu_usage = Convert::ToDouble(hardware->Sensors[i]->Value);
                    return true;
                }
            }
        }
        return false;
    }

    bool COpenHardwareMonitor::GetHardwarePower(IHardware^ hardware, float& power)
    {
        power = -1;
        float firstNonZeroPower = -1;

        // 记录硬件类型
        std::wstring hwType;
        switch (hardware->HardwareType)
        {
        case HardwareType::Cpu: hwType = L"CPU"; break;
        case HardwareType::GpuNvidia: hwType = L"GPU_Nvidia"; break;
        case HardwareType::GpuAmd: hwType = L"GPU_AMD"; break;
        case HardwareType::GpuIntel: hwType = L"GPU_Intel"; break;
        default: hwType = L"Unknown"; break;
        }

        WriteLog(L"[Power] Scanning sensors for " + hwType);

        // 第一遍：找到所有功率传感器，优先选择 Package 类型的汇总值
        for (int i = 0; i < hardware->Sensors->Length; i++)
        {
            if (hardware->Sensors[i]->SensorType == SensorType::Power)
            {
                String^ name = hardware->Sensors[i]->Name;
                float value = Convert::ToSingle(hardware->Sensors[i]->Value);
                std::wstring nameW = ClrStringToStdWstring(name);

                WriteLog(L"[Power]   Sensor: '" + nameW + L"' = " + std::to_wstring(value) + L"W");

                // 记录第一个非零值
                if (firstNonZeroPower < 0 && value > 0)
                    firstNonZeroPower = value;

                // 优先匹配 Package/CPU Package/GPU Package 等汇总传感器
                String^ nameLower = name->ToLower();
                if (nameLower->Contains("package") ||
                    nameLower->Contains("cpu total") ||
                    nameLower->Contains("gpu total") ||
                    nameLower->Contains("soc"))
                {
                    if (value > 0)
                    {
                        power = value;
                        WriteLog(L"[Power]   -> Selected (Package/Total): " + std::to_wstring(power) + L"W");
                        return true;
                    }
                    else
                    {
                        WriteLog(L"[Power]   -> Package sensor found but value is 0, skipping");
                    }
                }
            }
        }

        // 第二遍：如果没有找到非零的汇总值，使用第一个非零值
        if (power < 0 && firstNonZeroPower > 0)
        {
            power = firstNonZeroPower;
            WriteLog(L"[Power]   -> Selected (first non-zero): " + std::to_wstring(power) + L"W");
            return true;
        }

        // 第三遍：如果都是零，取第一个功率传感器
        for (int i = 0; i < hardware->Sensors->Length; i++)
        {
            if (hardware->Sensors[i]->SensorType == SensorType::Power)
            {
                power = Convert::ToSingle(hardware->Sensors[i]->Value);
                WriteLog(L"[Power]   -> Selected (first sensor, may be 0): " + std::to_wstring(power) + L"W");
                return true;
            }
        }

        // 如果当前硬件没有功率传感器，在 SubHardware 中寻找
        WriteLog(L"[Power]   No power sensors found, checking SubHardware...");
        for (int i = 0; i < hardware->SubHardware->Length; i++)
        {
            if (GetHardwarePower(hardware->SubHardware[i], power))
                return true;
        }

        WriteLog(L"[Power]   No power data available for " + hwType);
        return false;
    }

    bool COpenHardwareMonitor::GetHardwareTemperature(IHardware^ hardware, float& temperature)
    {
        temperature = -1;
        std::vector<float> all_temperature;
        float core_temperature{ -1 };
        System::String^ temperature_name;
        switch (hardware->HardwareType)
        {
        case HardwareType::Cpu:
            temperature_name = L"Core Average";
            break;
        case HardwareType::GpuNvidia: case HardwareType::GpuAmd: case HardwareType::GpuIntel:
            temperature_name = L"GPU Core";
            break;
        default:
            break;
        }
        for (int i = 0; i < hardware->Sensors->Length; i++)
        {
            //找到温度传感器
            if (hardware->Sensors[i]->SensorType == SensorType::Temperature)
            {
                float cur_temperture = Convert::ToDouble(hardware->Sensors[i]->Value);
                all_temperature.push_back(cur_temperture);
                if (hardware->Sensors[i]->Name == temperature_name) //如果找到了名称为temperature_name的温度传感器，则将温度保存到core_temperature里
                    core_temperature = cur_temperture;
            }
        }
        if (core_temperature >= 0)
        {
            temperature = core_temperature;
            return true;
        }
        if (!all_temperature.empty())
        {
            //如果有多个温度传感器，则取平均值
            float sum{};
            for (auto i : all_temperature)
                sum += i;
            temperature = sum / all_temperature.size();
            return true;
        }
        //如果没有找到温度传感器，则在SubHardware中寻找
        for (int i = 0; i < hardware->SubHardware->Length; i++)
        {
            if (GetHardwareTemperature(hardware->SubHardware[i], temperature))
                return true;
        }
        return false;
    }

    bool COpenHardwareMonitor::GetCpuTemperature(IHardware^ hardware, float& temperature)
    {
        temperature = -1;
        m_all_cpu_temperature.clear();
        for (int i = 0; i < hardware->Sensors->Length; i++)
        {
            //找到温度传感器
            if (hardware->Sensors[i]->SensorType == SensorType::Temperature)
            {
                String^ name = hardware->Sensors[i]->Name;
                //保存每个CPU传感器的温度
                m_all_cpu_temperature[ClrStringToStdWstring(name)] = Convert::ToDouble(hardware->Sensors[i]->Value);
            }
        }
        //计算平均温度
        if (!m_all_cpu_temperature.empty())
        {
            float sum{};
            for (const auto& item : m_all_cpu_temperature)
                sum += item.second;
            temperature = sum / m_all_cpu_temperature.size();
        }
        return temperature > 0;
    }

    bool COpenHardwareMonitor::GetGpuUsage(IHardware^ hardware, float& gpu_usage)
    {
        float usage_max = 0;
        for (int i = 0; i < hardware->Sensors->Length; i++)
        {
            //找到负载
            if (hardware->Sensors[i]->SensorType == SensorType::Load)
            {
                float cur_gpu_usage = Convert::ToDouble(hardware->Sensors[i]->Value);
                if (hardware->Sensors[i]->Name == L"GPU Core")
                {
                    gpu_usage = cur_gpu_usage;
                    return true;
                }

                //计算最大值
                if (cur_gpu_usage > usage_max)
                    usage_max = cur_gpu_usage;
            }
        }
        gpu_usage = usage_max;
        return true;
    }

    bool COpenHardwareMonitor::GetHddUsage(IHardware^ hardware, float& hdd_usage)
    {
        for (int i = 0; i < hardware->Sensors->Length; i++)
        {
            //找到负载
            if (hardware->Sensors[i]->SensorType == SensorType::Load)
            {
                if (hardware->Sensors[i]->Name == L"Total Activity")
                {
                    hdd_usage = Convert::ToDouble(hardware->Sensors[i]->Value);
                    return true;
                }
            }
        }
        return false;
    }

    COpenHardwareMonitor::COpenHardwareMonitor()
    {
        ResetAllValues();
    }

    COpenHardwareMonitor::~COpenHardwareMonitor()
    {
        MonitorGlobal::Instance()->UnInit();
    }

    void COpenHardwareMonitor::ResetAllValues()
    {
        m_cpu_temperature = -1;
        m_gpu_nvidia_temperature = -1;
        m_gpu_ati_temperature = -1;
        m_gpu_intel_temperature = -1;
        m_hdd_temperature = -1;
        m_main_board_temperature = -1;
        m_gpu_nvidia_usage = -1;
        m_gpu_ati_usage = -1;
        m_gpu_intel_usage = -1;
        m_all_hdd_temperature.clear();
        m_all_hdd_usage.clear();
        m_cpu_freq = -1;
        m_cpu_usage = -1;
        m_cpu_power = -1;
        m_gpu_power = -1;
        // 不重置缓存和连续0计数，让跨周期缓存生效
        // m_cpu_power_last_valid = -1;  // 保留
        // m_gpu_power_last_valid = -1;  // 保留
        // m_cpu_power_zero_count = 0;   // 保留
        // m_gpu_power_zero_count = 0;   // 保留
    }

    void COpenHardwareMonitor::InsertValueToMap(std::map<std::wstring, float>& value_map, const std::wstring& key, float value)
    {
        auto iter = value_map.find(key);
        if (iter == value_map.end())
        {
            value_map[key] = value;
        }
        else
        {
            std::wstring key_exist = iter->first;
            size_t index = key_exist.rfind(L'#');   //查找字符串是否含有#号
            if (index != std::wstring::npos)
            {
                //取到#号后面的数字，将其加1
                int num = _wtoi(key_exist.substr(index + 1).c_str());
                num++;
                key_exist = key_exist.substr(0, index + 1);
                key_exist += std::to_wstring(num);
            }
            else //没有#号则在末尾添加" #1"
            {
                key_exist += L" #1";
            }
            value_map[key_exist] = value;
        }
    }

    void COpenHardwareMonitor::GetHardwareInfo()
    {
        ResetAllValues();
        error_message.clear();
        try
        {
            auto computer = MonitorGlobal::Instance()->computer;
            computer->Accept(MonitorGlobal::Instance()->updateVisitor);
            for (int i = 0; i < computer->Hardware->Count; i++)
            {
                //查找硬件类型
                switch (computer->Hardware[i]->HardwareType)
                {
                case HardwareType::Cpu:
                    if (m_cpu_temperature < 0)
                        GetCpuTemperature(computer->Hardware[i], m_cpu_temperature);
                    if (m_cpu_freq < 0)
                        GetCPUFreq(computer->Hardware[i], m_cpu_freq);
                    if (m_cpu_usage < 0)
                        GetCpuUsage(computer->Hardware[i], m_cpu_usage);
                    if (m_cpu_power < 0)
                    {
                        float power = -1;
                        GetHardwarePower(computer->Hardware[i], power);
                        WriteLog(L"[HW] CPU power read: " + std::to_wstring(power) + L"W, cache: " + std::to_wstring(m_cpu_power_last_valid) + L"W, zero_count: " + std::to_wstring(m_cpu_power_zero_count));

                        if (power > 0.5)  // 有效读数（阈值0.5W避免噪声）
                        {
                            m_cpu_power = power;
                            m_cpu_power_last_valid = power;
                            m_cpu_power_zero_count = 0;  // 重置连续0计数
                            WriteLog(L"[HW] CPU power updated to " + std::to_wstring(m_cpu_power) + L"W");
                        }
                        else
                        {
                            m_cpu_power_zero_count++;
                            // 连续5次返回0才使用缓存，避免瞬时0导致的问题
                            if (m_cpu_power_zero_count >= 5 && m_cpu_power_last_valid > 0)
                            {
                                m_cpu_power = m_cpu_power_last_valid;
                                WriteLog(L"[HW] CPU power using cache (5 consecutive zeros): " + std::to_wstring(m_cpu_power) + L"W");
                            }
                            else
                            {
                                m_cpu_power = 0;  // 显示0而不是缓存，让用户知道传感器可能有问题
                                WriteLog(L"[HW] CPU power showing 0 (zero_count: " + std::to_wstring(m_cpu_power_zero_count) + L")");
                            }
                        }
                    }
                    break;
                case HardwareType::GpuNvidia:
                    if (m_gpu_nvidia_temperature < 0)
                        GetHardwareTemperature(computer->Hardware[i], m_gpu_nvidia_temperature);
                    if (m_gpu_nvidia_usage < 0)
                        GetGpuUsage(computer->Hardware[i], m_gpu_nvidia_usage);
                    if (m_gpu_power < 0)
                    {
                        float power = -1;
                        GetHardwarePower(computer->Hardware[i], power);
                        WriteLog(L"[HW] GPU(Nvidia) power read: " + std::to_wstring(power) + L"W, cache: " + std::to_wstring(m_gpu_power_last_valid) + L"W, zero_count: " + std::to_wstring(m_gpu_power_zero_count));

                        if (power > 0.5)
                        {
                            m_gpu_power = power;
                            m_gpu_power_last_valid = power;
                            m_gpu_power_zero_count = 0;
                            WriteLog(L"[HW] GPU(Nvidia) power updated to " + std::to_wstring(m_gpu_power) + L"W");
                        }
                        else
                        {
                            m_gpu_power_zero_count++;
                            if (m_gpu_power_zero_count >= 5 && m_gpu_power_last_valid > 0)
                            {
                                m_gpu_power = m_gpu_power_last_valid;
                                WriteLog(L"[HW] GPU(Nvidia) power using cache (5 consecutive zeros): " + std::to_wstring(m_gpu_power) + L"W");
                            }
                            else
                            {
                                m_gpu_power = 0;
                                WriteLog(L"[HW] GPU(Nvidia) power showing 0 (zero_count: " + std::to_wstring(m_gpu_power_zero_count) + L")");
                            }
                        }
                    }
                    break;
                case HardwareType::GpuAmd:
                    if (m_gpu_ati_temperature < 0)
                        GetHardwareTemperature(computer->Hardware[i], m_gpu_ati_temperature);
                    if (m_gpu_ati_usage < 0)
                        GetGpuUsage(computer->Hardware[i], m_gpu_ati_usage);
                    if (m_gpu_power < 0)
                    {
                        float power = -1;
                        GetHardwarePower(computer->Hardware[i], power);
                        WriteLog(L"[HW] GPU(AMD) power read: " + std::to_wstring(power) + L"W, cache: " + std::to_wstring(m_gpu_power_last_valid) + L"W, zero_count: " + std::to_wstring(m_gpu_power_zero_count));

                        if (power > 0.5)
                        {
                            m_gpu_power = power;
                            m_gpu_power_last_valid = power;
                            m_gpu_power_zero_count = 0;
                            WriteLog(L"[HW] GPU(AMD) power updated to " + std::to_wstring(m_gpu_power) + L"W");
                        }
                        else
                        {
                            m_gpu_power_zero_count++;
                            if (m_gpu_power_zero_count >= 5 && m_gpu_power_last_valid > 0)
                            {
                                m_gpu_power = m_gpu_power_last_valid;
                                WriteLog(L"[HW] GPU(AMD) power using cache (5 consecutive zeros): " + std::to_wstring(m_gpu_power) + L"W");
                            }
                            else
                            {
                                m_gpu_power = 0;
                                WriteLog(L"[HW] GPU(AMD) power showing 0 (zero_count: " + std::to_wstring(m_gpu_power_zero_count) + L")");
                            }
                        }
                    }
                    break;
                case HardwareType::GpuIntel:
                    if (m_gpu_intel_temperature < 0)
                        GetHardwareTemperature(computer->Hardware[i], m_gpu_intel_temperature);
                    if (m_gpu_intel_usage < 0)
                        GetGpuUsage(computer->Hardware[i], m_gpu_intel_usage);
                    if (m_gpu_power < 0)
                    {
                        float power = -1;
                        GetHardwarePower(computer->Hardware[i], power);
                        WriteLog(L"[HW] GPU(Intel) power read: " + std::to_wstring(power) + L"W, cache: " + std::to_wstring(m_gpu_power_last_valid) + L"W, zero_count: " + std::to_wstring(m_gpu_power_zero_count));

                        if (power > 0.5)
                        {
                            m_gpu_power = power;
                            m_gpu_power_last_valid = power;
                            m_gpu_power_zero_count = 0;
                            WriteLog(L"[HW] GPU(Intel) power updated to " + std::to_wstring(m_gpu_power) + L"W");
                        }
                        else
                        {
                            m_gpu_power_zero_count++;
                            if (m_gpu_power_zero_count >= 5 && m_gpu_power_last_valid > 0)
                            {
                                m_gpu_power = m_gpu_power_last_valid;
                                WriteLog(L"[HW] GPU(Intel) power using cache (5 consecutive zeros): " + std::to_wstring(m_gpu_power) + L"W");
                            }
                            else
                            {
                                m_gpu_power = 0;
                                WriteLog(L"[HW] GPU(Intel) power showing 0 (zero_count: " + std::to_wstring(m_gpu_power_zero_count) + L")");
                            }
                        }
                    }
                    break;
                case HardwareType::Storage:
                {
                    float cur_hdd_temperature = -1;
                    GetHardwareTemperature(computer->Hardware[i], cur_hdd_temperature);
                    //m_all_hdd_temperature[ClrStringToStdWstring(computer->Hardware[i]->Name)] = cur_hdd_temperature;
                    InsertValueToMap(m_all_hdd_temperature, ClrStringToStdWstring(computer->Hardware[i]->Name), cur_hdd_temperature);
                    float cur_hdd_usage = -1;
                    GetHddUsage(computer->Hardware[i], cur_hdd_usage);
                    //m_all_hdd_usage[ClrStringToStdWstring(computer->Hardware[i]->Name)] = cur_hdd_usage;
                    InsertValueToMap(m_all_hdd_usage, ClrStringToStdWstring(computer->Hardware[i]->Name), cur_hdd_usage);
                    if (m_hdd_temperature < 0)
                        m_hdd_temperature = cur_hdd_temperature;
                }
                break;
                case HardwareType::Motherboard:
                    if (m_main_board_temperature < 0)
                        GetHardwareTemperature(computer->Hardware[i], m_main_board_temperature);
                    break;
                default:
                    break;
                }
            }
        }
        catch (System::Exception^ e)
        {
            error_message = ClrStringToStdWstring(e->Message);
        }
    }

    ////////////////////////////////////////////////////////////////////////////////////
    MonitorGlobal::MonitorGlobal()
    {

    }

    MonitorGlobal::~MonitorGlobal()
    {

    }

    void MonitorGlobal::Init()
    {
        updateVisitor = gcnew UpdateVisitor();
        computer = gcnew Computer();
        computer->Open();
    }

    void MonitorGlobal::UnInit()
    {
        computer->Close();
    }

}
