#pragma once

namespace shared
{
   namespace process
   {
      //--------------------------------------------------------------
      /// \brief The interpreter log configuration
      //--------------------------------------------------------------
      class CYadomsSubModuleLogConfiguration
      {
      public:
         //--------------------------------------------------------------
         /// \brief Constructor
         //--------------------------------------------------------------
         CYadomsSubModuleLogConfiguration();

         //--------------------------------------------------------------
         /// \brief Destructor
         //--------------------------------------------------------------
         virtual ~CYadomsSubModuleLogConfiguration();

         //--------------------------------------------------------------
         /// \brief Configure the interpreter logger, with a log level and a file path
         /// \param [in] logLevel      The requested log level
         /// \param [in] logfilepath   The log file path; spdlog rotates it daily.
         //--------------------------------------------------------------
         void configure(const std::string& logLevel,
                        boost::filesystem::path& logfilepath);
      };
   }
} // namespace shared::process


