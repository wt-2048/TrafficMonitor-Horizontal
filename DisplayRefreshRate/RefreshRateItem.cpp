#include "RefreshRateItem.h"

#include <cmath>
#include <windows.h>

const wchar_t* CRefreshRateItem::GetItemName() const
{
    return L"实时帧率";
}

const wchar_t* CRefreshRateItem::GetItemId() const
{
    return L"Fps6R2c9";
}

const wchar_t* CRefreshRateItem::GetItemLableText() const
{
    return L"帧率: ";
}

const wchar_t* CRefreshRateItem::GetItemValueText() const
{
    return m_value.c_str();
}

const wchar_t* CRefreshRateItem::GetItemValueSampleText() const
{
    return L"240 Hz";
}

void CRefreshRateItem::Update()
{
    unsigned long process_id{};
    HWND foreground_window = GetForegroundWindow();
    if (foreground_window != nullptr)
        GetWindowThreadProcessId(foreground_window, &process_id);
    if (process_id == GetCurrentProcessId())
        process_id = 0;

    m_capture.SetTargetProcess(process_id);
    m_capture.Start();
    const double frame_rate = m_capture.GetFrameRate();
    m_value = frame_rate < 0.0
        ? L"-- Hz"
        : std::to_wstring(static_cast<unsigned long>(std::lround(frame_rate))) + L" Hz";
}
