#pragma once


namespace logging
{
   class CLogConfigurationImpl
   {
   public:
      CLogConfigurationImpl();
      virtual ~CLogConfigurationImpl();
      void configure(const std::string& logLevel,
                     const boost::filesystem::path& logPath);
   };
} // namespace logging


