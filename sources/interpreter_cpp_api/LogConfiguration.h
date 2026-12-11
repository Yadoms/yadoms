#pragma once

namespace interpreter_cpp_api
{
   //--------------------------------------------------------------
   /// \brief The specific log configuration for interpreters
   //--------------------------------------------------------------
   class CLogConfiguration
   {
   public:
      CLogConfiguration();
      virtual ~CLogConfiguration();

      void configure(const std::string& logLevel,
                     boost::filesystem::path& logfilepath);
   };
} // namespace interpreter_cpp_api


