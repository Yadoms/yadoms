#pragma once
#include "IPathProvider.h"
#include "startupOptions/IStartupOptions.h"

//-----------------------------------------------------------------------------
/// \brief   Application Paths
//-----------------------------------------------------------------------------
class CPathProvider : public IPathProvider
{
public:
   //-----------------------------------------------------------------------------
   /// \brief		                  Constructor
   /// \param[in] startupOptions    Startup options
   /// \note                        Also create needed base folders if not exist (logs, plugins...)
   //-----------------------------------------------------------------------------
   explicit CPathProvider(boost::shared_ptr<const startupOptions::IStartupOptions> startupOptions);

   //-----------------------------------------------------------------------------
   /// \brief		                     Destructor
   //-----------------------------------------------------------------------------
   virtual ~CPathProvider();

   // IPathProvider implementation
   const std::filesystem::path& logsPath() const override;
   const std::filesystem::path& webServerPath() const override;
   const std::filesystem::path& widgetsPath() const override;
   const std::filesystem::path& pluginsLogPath() const override;
   const std::filesystem::path& pluginsDataPath() const override;
   const std::filesystem::path& pluginsPath() const override;
   const std::filesystem::path& scriptsPath() const override;
   const std::filesystem::path& scriptsLogPath() const override;
   const std::filesystem::path& scriptInterpretersPath() const override;
   const std::filesystem::path& scriptInterpretersLogPath() const override;
   const std::filesystem::path& databaseSqliteFile() const override;
   const std::filesystem::path& backupPath() const override;
   // [END] IPathProvider implementation

private:
   const std::filesystem::path m_logsPath;
   const std::filesystem::path m_dataPath;
   const std::filesystem::path m_webServerPath;
   const std::filesystem::path m_widgetsPath;
   const std::filesystem::path m_pluginsLogPath;
   const std::filesystem::path m_pluginsDataPath;
   const std::filesystem::path m_scriptsLogPath;

   const std::filesystem::path m_pluginsPath;

   const std::filesystem::path m_scriptsPath;

   const std::filesystem::path m_scriptInterpretersPath;
   const std::filesystem::path m_scriptInterpretersLogPath;

   const std::filesystem::path m_databaseSqliteFile;
   const std::filesystem::path m_backupPath;
};

