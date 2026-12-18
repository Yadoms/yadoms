#include "stdafx.h"
#include "PathProvider.h"

CPathProvider::CPathProvider(boost::shared_ptr<const startupOptions::IStartupOptions> startupOptions)
   : m_logsPath(startupOptions->getLogPath()),
     m_dataPath("data"),
     m_webServerPath(startupOptions->getWebServerInitialPath()),
     m_widgetsPath(m_webServerPath / "widgets"),
     m_pluginsLogPath(m_logsPath / "plugins"),
     m_pluginsDataPath(m_dataPath / "plugins"),
     m_scriptsLogPath(m_logsPath / "scripts"),
     m_pluginsPath(startupOptions->getPluginsPath()),
     m_scriptsPath("scripts"),
     m_scriptInterpretersPath(startupOptions->getScriptInterpretersPath()),
     m_scriptInterpretersLogPath(m_logsPath / "scriptInterpreters"),
     m_databaseSqliteFile(startupOptions->getDatabaseSqliteFile()),
     m_backupPath(startupOptions->getBackupPath())
{
   if (!std::filesystem::exists(m_logsPath))
      std::filesystem::create_directories(m_logsPath);
   if (!std::filesystem::exists(m_dataPath))
      std::filesystem::create_directories(m_dataPath);
   if (!std::filesystem::exists(m_pluginsLogPath))
      std::filesystem::create_directories(m_pluginsLogPath);
   if (!std::filesystem::exists(m_pluginsDataPath))
      std::filesystem::create_directories(m_pluginsDataPath);
   if (!std::filesystem::exists(m_scriptsLogPath))
      std::filesystem::create_directories(m_scriptsLogPath);
   if (!std::filesystem::exists(m_pluginsPath))
      std::filesystem::create_directories(m_pluginsPath);
   if (!std::filesystem::exists(m_scriptsPath))
      std::filesystem::create_directories(m_scriptsPath);
   if (!std::filesystem::exists(m_scriptInterpretersPath))
      std::filesystem::create_directories(m_scriptInterpretersPath);
   if (!std::filesystem::exists(m_scriptInterpretersLogPath))
      std::filesystem::create_directories(m_scriptInterpretersLogPath);
   if (!std::filesystem::exists(m_backupPath))
      std::filesystem::create_directories(m_backupPath);
}

CPathProvider::~CPathProvider()
{
}


const std::filesystem::path& CPathProvider::logsPath() const
{
   return m_logsPath;
}

const std::filesystem::path& CPathProvider::webServerPath() const
{
   return m_webServerPath;
}

const std::filesystem::path& CPathProvider::widgetsPath() const
{
   return m_widgetsPath;
}

const std::filesystem::path& CPathProvider::pluginsLogPath() const
{
   return m_pluginsLogPath;
}

const std::filesystem::path& CPathProvider::pluginsDataPath() const
{
   return m_pluginsDataPath;
}

const std::filesystem::path& CPathProvider::pluginsPath() const
{
   return m_pluginsPath;
}

const std::filesystem::path& CPathProvider::scriptsPath() const
{
   return m_scriptsPath;
}

const std::filesystem::path& CPathProvider::scriptsLogPath() const
{
   return m_scriptsLogPath;
}

const std::filesystem::path& CPathProvider::scriptInterpretersPath() const
{
   return m_scriptInterpretersPath;
}

const std::filesystem::path& CPathProvider::scriptInterpretersLogPath() const
{
   return m_scriptInterpretersLogPath;
}

const std::filesystem::path& CPathProvider::databaseSqliteFile() const
{
   return m_databaseSqliteFile;
}

const std::filesystem::path& CPathProvider::backupPath() const
{
   return m_backupPath;
}
