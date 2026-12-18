#pragma once
#include <memory>
#include <spdlog/common.h>
#include <sstream>
#include <string>
#include "ILogStream.h"

namespace spdlog
{
   class logger;
}

namespace shared
{
   namespace logInternal
   {
      class CLogStreamEnhanced : public ILogStream
      {
      public:
         explicit CLogStreamEnhanced(std::shared_ptr<spdlog::logger> logger);
         virtual ~CLogStreamEnhanced();

         std::ostream& fatal() override;
         std::ostream& critical() override;
         std::ostream& error() override;
         std::ostream& warning() override;
         std::ostream& notice() override;
         std::ostream& information() override;
         std::ostream& debug() override;
         std::ostream& trace() override;

      private:
         std::ostream& stream(spdlog::level::level_enum level, const std::string& levelName);

         std::shared_ptr<spdlog::logger> m_internalLogger;
         spdlog::level::level_enum m_currentLevel;
         std::string m_currentLevelName;
         std::stringstream m_buffer;
      };
   } // namespace logInternal
} // namespace shared
