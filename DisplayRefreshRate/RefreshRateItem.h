#pragma once

#include "PluginInterface.h"
#include "PresentMonCapture.h"
#include <string>

class CRefreshRateItem final : public IPluginItem
{
public:
    const wchar_t* GetItemName() const override;
    const wchar_t* GetItemId() const override;
    const wchar_t* GetItemLableText() const override;
    const wchar_t* GetItemValueText() const override;
    const wchar_t* GetItemValueSampleText() const override;

    void Update();

private:
    CPresentMonCapture m_capture;
    std::wstring m_value{ L"-- Hz" };
};
