#include "stdafx.h"
#include "LogStreamEnhanced.h"
#include "../Log.h"
#include <spdlog/logger.h>

namespace shared
{
   namespace logInternal
   {
      CLogStreamEnhanced::CLogStreamEnhanced(std::shared_ptr<spdlog::logger> logger)
         : m_internalLogger(std::move(logger)),
           m_currentLevel(spdlog::level::info),
           m_currentLevelName("Information")
      {
      }

      CLogStreamEnhanced::~CLogStreamEnhanced()
      {
         if (m_internalLogger && m_internalLogger->should_log(m_currentLevel))
         {
            const auto& threadName = CLog::getCurrentThreadName();
            const auto message = threadName + " : [" + m_currentLevelName + "] : " + m_buffer.str();
            m_internalLogger->log(m_currentLevel, "{}", message);
         }
      }

      std::ostream& CLogStreamEnhanced::stream(const spdlog::level::level_enum level,
                                               const std::string& levelName)
      {
         m_currentLevel = level;
         m_currentLevelName = levelName;
         return m_buffer;
      }

      std::ostream& CLogStreamEnhanced::fatal() { return stream(spdlog::level::critical, "Fatal"); }
      std::ostream& CLogStreamEnhanced::critical() { return stream(spdlog::level::critical, "Critical"); }
      std::ostream& CLogStreamEnhanced::error() { return stream(spdlog::level::err, "Error"); }
      std::ostream& CLogStreamEnhanced::warning() { return stream(spdlog::level::warn, "Warning"); }
      std::ostream& CLogStreamEnhanced::notice() { return stream(spdlog::level::info, "Notice"); }
      std::ostream& CLogStreamEnhanced::information() { return stream(spdlog::level::info, "Information"); }
      std::ostream& CLogStreamEnhanced::debug() { return stream(spdlog::level::debug, "Debug"); }
      std::ostream& CLogStreamEnhanced::trace() { return stream(spdlog::level::trace, "Trace"); }
   } // namespace logInternal
} // namespace shared
