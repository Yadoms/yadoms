#include "stdafx.h"
#include "Log.h"
#include "logInternal/LogStreamEnhanced.h"
#include "process/CoutCerrConsoleLogChannel.h"
#include <boost/filesystem.hpp>
#include <spdlog/logger.h>
#include <spdlog/sinks/daily_file_sink.h>
#include <spdlog/spdlog.h>
#include <algorithm>
#include <cctype>
#include <mutex>
#include <stdexcept>
#include <vector>

namespace shared
{
   namespace
   {
      std::string& currentThreadNameStorage()
      {
         thread_local std::string name;
         return name;
      }

      std::mutex& loggerMutex()
      {
         static std::mutex mutex;
         return mutex;
      }

      spdlog::level::level_enum toSpdlogLevel(const std::string& value)
      {
         auto level = value;
         std::transform(level.begin(), level.end(), level.begin(), [](const unsigned char character)
         {
            return static_cast<char>(std::tolower(character));
         });

         if (level == "none" || level == "off") return spdlog::level::off;
         if (level == "fatal" || level == "critical") return spdlog::level::critical;
         if (level == "error") return spdlog::level::err;
         if (level == "warning" || level == "warn") return spdlog::level::warn;
         if (level == "notice" || level == "information" || level == "info") return spdlog::level::info;
         if (level == "debug") return spdlog::level::debug;
         if (level == "trace") return spdlog::level::trace;
         throw std::invalid_argument("Unsupported log level: " + value);
      }

      std::shared_ptr<spdlog::logger> makeLogger(const std::string& logLevel,
                                                  const std::string& logFilePath,
                                                  const bool consoleOutput)
      {
         std::vector<spdlog::sink_ptr> sinks;
         if (consoleOutput)
            sinks.push_back(std::make_shared<process::CCoutCerrConsoleLogSink>());
         if (!logFilePath.empty())
         {
            const boost::filesystem::path filePath(logFilePath);
            const auto directory = filePath.parent_path();
            if (!directory.empty() && !boost::filesystem::exists(directory))
               boost::filesystem::create_directories(directory);
            sinks.push_back(std::make_shared<spdlog::sinks::daily_file_sink_mt>(logFilePath, 0, 0, false, 7));
         }
         if (sinks.empty())
            sinks.push_back(std::make_shared<process::CCoutCerrConsoleLogSink>());

         for (const auto& sink : sinks)
            sink->set_pattern("%H:%M:%S : %v");

         auto logger = std::make_shared<spdlog::logger>("YadomsLogger", sinks.begin(), sinks.end());
         logger->set_level(toSpdlogLevel(logLevel));
         logger->flush_on(spdlog::level::trace);
         return logger;
      }

      std::shared_ptr<spdlog::logger>& currentLogger()
      {
         static std::shared_ptr<spdlog::logger> logger = makeLogger("information", "", true);
         return logger;
      }
   }

   boost::shared_ptr<logInternal::ILogStream> CLog::logStream()
   {
      return boost::make_shared<logInternal::CLogStreamEnhanced>(logger());
   }

   void CLog::configure(const std::string& logLevel,
                        const std::string& logFilePath,
                        const bool consoleOutput)
   {
      auto configuredLogger = makeLogger(logLevel, logFilePath, consoleOutput);
      std::lock_guard<std::mutex> lock(loggerMutex());
      currentLogger() = std::move(configuredLogger);
   }

   std::shared_ptr<spdlog::logger> CLog::logger()
   {
      std::lock_guard<std::mutex> lock(loggerMutex());
      return currentLogger();
   }

   void CLog::setThreadName(const std::string& name)
   {
      currentThreadNameStorage() = name;
   }

   const std::string& CLog::getCurrentThreadName()
   {
      return currentThreadNameStorage();
   }
} // namespace shared
