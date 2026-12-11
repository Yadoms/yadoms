#pragma once
#include <spdlog/sinks/sink.h>
#include <mutex>


namespace shared
{
   namespace process
   {
      //--------------------------------------------------------------
      ///\brief A dual-console log channel, to output to std::cout and std::cerr depending on log level
      //--------------------------------------------------------------
      class CCoutCerrConsoleLogSink final : public spdlog::sinks::sink
      {
      public:
         CCoutCerrConsoleLogSink();

         void log(const spdlog::details::log_msg& message) override;
         void flush() override;
         void set_pattern(const std::string& pattern) override;
         void set_formatter(std::unique_ptr<spdlog::formatter> formatter) override;

      private:
         std::mutex m_mutex;
         std::unique_ptr<spdlog::formatter> m_formatter;
      };
   }
} // namespace shared::process