#pragma once

#include <atomic>
#include <chrono>
#include <cstddef>
#include <deque>
#include <mutex>
#include <string>
#include <thread>
#include <vector>
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

class CPresentMonCapture final
{
public:
    ~CPresentMonCapture();

    bool Start();
    void Stop();
    void SetTargetProcess(unsigned long process_id);
    double GetFrameRate();

private:
    struct FrameSample
    {
        std::chrono::steady_clock::time_point received_at;
        double display_interval_ms{};
    };

    void ReadOutput();
    void ProcessLine(const std::string& line);
    static std::vector<std::string> SplitCsvLine(const std::string& line);
    static double CalculateFrameRate(const std::deque<FrameSample>& samples, std::chrono::steady_clock::time_point now);

    HANDLE m_process{};
    HANDLE m_stdout_read{};
    unsigned long m_capture_process_id{};
    std::thread m_reader_thread;
    std::string m_output_buffer;
    std::chrono::steady_clock::time_point m_last_start_attempt{};

    std::atomic<unsigned long> m_target_process{};
    std::mutex m_samples_mutex;
    std::deque<FrameSample> m_samples;
    std::deque<FrameSample> m_target_samples;

    std::size_t m_process_id_column{};
    std::size_t m_display_interval_column{};
    bool m_header_ready{};
};
