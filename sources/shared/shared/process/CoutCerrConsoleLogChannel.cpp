#include "stdafx.h"
#include "CoutCerrConsoleLogChannel.h"
#include <spdlog/pattern_formatter.h>
#include <iostream>

namespace shared
{
   namespace process
   {
      CCoutCerrConsoleLogSink::CCoutCerrConsoleLogSink()
         : m_formatter(std::make_unique<spdlog::pattern_formatter>())
      {
      }

      void CCoutCerrConsoleLogSink::log(const spdlog::details::log_msg& message)
      {
         std::lock_guard<std::mutex> lock(m_mutex);
         spdlog::memory_buf_t formatted;
         m_formatter->format(message, formatted);
         auto& output = message.level >= spdlog::level::err ? std::cerr : std::cout;
         output.write(formatted.data(), static_cast<std::streamsize>(formatted.size()));
         output.flush();
      }

      void CCoutCerrConsoleLogSink::flush()
      {
         std::lock_guard<std::mutex> lock(m_mutex);
         std::cout.flush();
         std::cerr.flush();
      }

      void CCoutCerrConsoleLogSink::set_pattern(const std::string& pattern)
      {
         std::lock_guard<std::mutex> lock(m_mutex);
         m_formatter = std::make_unique<spdlog::pattern_formatter>(pattern);
      }

      void CCoutCerrConsoleLogSink::set_formatter(std::unique_ptr<spdlog::formatter> formatter)
      {
         std::lock_guard<std::mutex> lock(m_mutex);
         m_formatter = std::move(formatter);
      }
   }
} // namespace shared::process
