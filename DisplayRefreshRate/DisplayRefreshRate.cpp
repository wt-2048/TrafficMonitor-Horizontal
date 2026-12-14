#include "DisplayRefreshRate.h"

IPluginItem* CDisplayRefreshRatePlugin::GetItem(int index)
{
    return index == 0 ? &m_refresh_rate_item : nullptr;
}

void CDisplayRefreshRatePlugin::DataRequired()
{
    m_refresh_rate_item.Update();
}

const wchar_t* CDisplayRefreshRatePlugin::GetInfo(PluginInfoIndex index)
{
    switch (index)
    {
    case TMI_NAME:
        return L"实时帧率";
    case TMI_DESCRIPTION:
        return L"通过 PresentMon 显示前台图形应用的实际显示帧率。";
    case TMI_AUTHOR:
        return L"TrafficMonitor";
    case TMI_COPYRIGHT:
        return L"";
    case TMI_VERSION:
        return L"2.0";
    case TMI_URL:
        return L"https://github.com/GameTechDev/PresentMon";
    default:
        return L"";
    }
}

ITMPlugin* TMPluginGetInstance()
{
    static CDisplayRefreshRatePlugin plugin;
    return &plugin;
}
