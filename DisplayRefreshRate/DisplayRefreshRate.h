#pragma once

#include "PluginInterface.h"
#include "RefreshRateItem.h"

class CDisplayRefreshRatePlugin final : public ITMPlugin
{
public:
    IPluginItem* GetItem(int index) override;
    void DataRequired() override;
    const wchar_t* GetInfo(PluginInfoIndex index) override;

private:
    CRefreshRateItem m_refresh_rate_item;
};

extern "C" __declspec(dllexport) ITMPlugin* TMPluginGetInstance();
