#include "PresentMonCapture.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>

extern "C" IMAGE_DOS_HEADER __ImageBase;

CPresentMonCapture::~CPresentMonCapture()
{
    Stop();
}

bool CPresentMonCapture::Start()
{
    if (m_process != nullptr && WaitForSingleObject(m_process, 0) == WAIT_TIMEOUT)
        return true;

    const auto now = std::chrono::steady_clock::now();
    if (now - m_last_start_attempt < std::chrono::seconds(10))
        return false;
    m_last_start_attempt = now;

    Stop();

    wchar_t module_path[MAX_PATH]{};
    if (GetModuleFileNameW(reinterpret_cast<HMODULE>(&__ImageBase), module_path, MAX_PATH) == 0)
        return false;
    std::wstring executable_path{ module_path };
    const std::size_t separator = executable_path.find_last_of(L"\\/");
    if (separator == std::wstring::npos)
        return false;
    executable_path = executable_path.substr(0, separator + 1) + L"PresentMon.exe";
    if (GetFileAttributesW(executable_path.c_str()) == INVALID_FILE_ATTRIBUTES)
        return false;

    SECURITY_ATTRIBUTES security_attributes{};
    security_attributes.nLength = sizeof(security_attributes);
    security_attributes.bInheritHandle = TRUE;

    HANDLE stdout_write{};
    if (!CreatePipe(&m_stdout_read, &stdout_write, &security_attributes, 0))
        return false;
    if (!SetHandleInformation(m_stdout_read, HANDLE_FLAG_INHERIT, 0))
    {
        CloseHandle(m_stdout_read);
        CloseHandle(stdout_write);
        m_stdout_read = nullptr;
        return false;
    }

    std::wstring command_line{ L"\"" + executable_path + L"\"" };
    command_line += L" --output_stdout --no_console_stats --exclude_dropped";
    command_line += L" --no_track_input --no_track_gpu";
    command_line += L" --session_name TrafficMonitorFrameRate --stop_existing_session";

    STARTUPINFOW startup_info{};
    startup_info.cb = sizeof(startup_info);
    startup_info.dwFlags = STARTF_USESTDHANDLES | STARTF_USESHOWWINDOW;
    startup_info.wShowWindow = SW_HIDE;
    startup_info.hStdInput = GetStdHandle(STD_INPUT_HANDLE);
    startup_info.hStdOutput = stdout_write;
    startup_info.hStdError = stdout_write;

    PROCESS_INFORMATION process_info{};
    std::vector<wchar_t> mutable_command(command_line.begin(), command_line.end());
    mutable_command.push_back(L'\0');
    const BOOL created = CreateProcessW(
        executable_path.c_str(), mutable_command.data(), nullptr, nullptr, TRUE,
        CREATE_NO_WINDOW | CREATE_NEW_PROCESS_GROUP, nullptr, nullptr,
        &startup_info, &process_info);
    CloseHandle(stdout_write);
    if (!created)
    {
        CloseHandle(m_stdout_read);
        m_stdout_read = nullptr;
        return false;
    }

    CloseHandle(process_info.hThread);
    m_process = process_info.hProcess;
    m_capture_process_id = process_info.dwProcessId;
    m_header_ready = false;
    m_output_buffer.clear();
    m_reader_thread = std::thread(&CPresentMonCapture::ReadOutput, this);
    return true;
}

void CPresentMonCapture::Stop()
{
    if (m_process != nullptr)
    {
        if (WaitForSingleObject(m_process, 0) == WAIT_TIMEOUT)
        {
            GenerateConsoleCtrlEvent(CTRL_BREAK_EVENT, m_capture_process_id);
            if (WaitForSingleObject(m_process, 1500) == WAIT_TIMEOUT)
            {
                TerminateProcess(m_process, 0);
                WaitForSingleObject(m_process, 1000);
            }
        }
        CloseHandle(m_process);
        m_process = nullptr;
        m_capture_process_id = 0;
    }

    if (m_reader_thread.joinable())
        m_reader_thread.join();
    if (m_stdout_read != nullptr)
    {
        CloseHandle(m_stdout_read);
        m_stdout_read = nullptr;
    }

    std::lock_guard<std::mutex> lock(m_samples_mutex);
    m_samples.clear();
    m_target_samples.clear();
}

void CPresentMonCapture::SetTargetProcess(unsigned long process_id)
{
    const unsigned long previous = m_target_process.exchange(process_id);
    if (previous != process_id)
    {
        std::lock_guard<std::mutex> lock(m_samples_mutex);
        m_target_samples.clear();
    }
}

double CPresentMonCapture::GetFrameRate()
{
    const auto now = std::chrono::steady_clock::now();
    std::lock_guard<std::mutex> lock(m_samples_mutex);
    const auto cutoff = now - std::chrono::seconds(2);
    while (!m_samples.empty() && m_samples.front().received_at < cutoff)
        m_samples.pop_front();
    while (!m_target_samples.empty() && m_target_samples.front().received_at < cutoff)
        m_target_samples.pop_front();

    double frame_rate = CalculateFrameRate(m_target_samples, now);
    if (frame_rate >= 0.0)
        return frame_rate;
    frame_rate = CalculateFrameRate(m_samples, now);
    if (frame_rate >= 0.0)
        return frame_rate;
    if (m_process == nullptr || WaitForSingleObject(m_process, 0) != WAIT_TIMEOUT)
        return -1.0;
    return 0.0;
}

double CPresentMonCapture::CalculateFrameRate(const std::deque<FrameSample>& samples, std::chrono::steady_clock::time_point now)
{
    double interval_sum{};
    std::size_t frame_count{};
    for (const FrameSample& sample : samples)
    {
        if (sample.received_at >= now - std::chrono::seconds(1))
        {
            interval_sum += sample.display_interval_ms;
            ++frame_count;
        }
    }

    if (frame_count < 2 || interval_sum <= 0.0)
        return -1.0;
    const double frame_rate = 1000.0 * static_cast<double>(frame_count) / interval_sum;
    if (!std::isfinite(frame_rate) || frame_rate > 10000.0)
        return -1.0;
    return frame_rate;
}

void CPresentMonCapture::ReadOutput()
{
    char buffer[4096];
    DWORD bytes_read{};
    while (ReadFile(m_stdout_read, buffer, sizeof(buffer), &bytes_read, nullptr) && bytes_read > 0)
    {
        m_output_buffer.append(buffer, bytes_read);
        std::size_t line_end{};
        while ((line_end = m_output_buffer.find('\n')) != std::string::npos)
        {
            std::string line = m_output_buffer.substr(0, line_end);
            m_output_buffer.erase(0, line_end + 1);
            if (!line.empty() && line.back() == '\r')
                line.pop_back();
            ProcessLine(line);
        }
    }
}

void CPresentMonCapture::ProcessLine(const std::string& line)
{
    if (line.empty())
        return;
    const std::vector<std::string> columns = SplitCsvLine(line);
    if (!m_header_ready)
    {
        if (columns.empty() || columns.front() != "Application")
            return;
        const auto find_column = [&columns](const char* name) {
            return static_cast<std::size_t>(std::find(columns.begin(), columns.end(), name) - columns.begin());
        };
        m_process_id_column = find_column("ProcessID");
        m_display_interval_column = find_column("MsBetweenDisplayChange");
        m_header_ready = m_process_id_column < columns.size() && m_display_interval_column < columns.size();
        return;
    }

    const std::size_t required_columns = std::max(m_process_id_column, m_display_interval_column) + 1;
    if (columns.size() < required_columns)
        return;
    const unsigned long process_id = std::strtoul(columns[m_process_id_column].c_str(), nullptr, 10);
    if (process_id == 0)
        return;

    const double display_interval = std::strtod(columns[m_display_interval_column].c_str(), nullptr);
    if (!std::isfinite(display_interval) || display_interval <= 0.0)
        return;

    const auto received_at = std::chrono::steady_clock::now();
    std::lock_guard<std::mutex> lock(m_samples_mutex);
    m_samples.push_back({ received_at, display_interval });
    if (process_id == m_target_process.load())
        m_target_samples.push_back({ received_at, display_interval });
}

std::vector<std::string> CPresentMonCapture::SplitCsvLine(const std::string& line)
{
    std::vector<std::string> columns;
    std::string current;
    bool quoted{};
    for (std::size_t i = 0; i < line.size(); ++i)
    {
        const char ch = line[i];
        if (ch == '"')
        {
            if (quoted && i + 1 < line.size() && line[i + 1] == '"')
            {
                current.push_back('"');
                ++i;
            }
            else
            {
                quoted = !quoted;
            }
        }
        else if (ch == ',' && !quoted)
        {
            columns.push_back(current);
            current.clear();
        }
        else
        {
            current.push_back(ch);
        }
    }
    columns.push_back(current);
    return columns;
}
