#pragma once
#include <memory>
#include <shared/process/IExternalProcessLogger.h>

namespace spdlog
{
   class logger;
}


namespace interpreter_cpp_api
{
   class CScriptLogger : public shared::process::IExternalProcessLogger
   {
   public:
      CScriptLogger(int scriptInstanceId,
                    const boost::filesystem::path& scriptLogPath);
      virtual ~CScriptLogger();

      // IExternalProcessLogger Implementation
      void init() override;
      void information(const std::string& line) override;
      void error(const std::string& line) override;
      void purgeLogFile() override;
      // [END] IExternalProcessLogger Implementation

      static void purgeLogFile(const boost::filesystem::path& scriptLogDirectory);

   private:
      std::shared_ptr<spdlog::logger> createLogger() const;

      boost::recursive_mutex m_logMutex;
      std::shared_ptr<spdlog::logger> m_logger;
      const std::string m_loggerName;
      const boost::filesystem::path m_scriptLogPath;
   };
} // namespace interpreter_cpp_api	
