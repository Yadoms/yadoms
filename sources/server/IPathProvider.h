#pragma once

//-----------------------------------------------------------------------------
/// \biref   Interface on Yadoms paths provider
//-----------------------------------------------------------------------------
class IPathProvider
{
public:
   virtual ~IPathProvider() {}

   //-----------------------------------------------------------------------------
   /// \brief		                     get the logs path
   /// \return  	                     the logs path, ususally {yadoms_binary_path}/logs
   //-----------------------------------------------------------------------------
   virtual const std::filesystem::path& logsPath() const = 0;

   //-----------------------------------------------------------------------------
   /// \brief		                     get the web server path
   /// \return  	                     the web server path, ususally {yadoms_binary_path}/www
   //-----------------------------------------------------------------------------
   virtual const std::filesystem::path& webServerPath() const = 0;

   //-----------------------------------------------------------------------------
   /// \brief		                     get the web server path
   /// \return  	                     the web server path, ususally {yadoms_binary_path}/www/widgets
   //-----------------------------------------------------------------------------
   virtual const std::filesystem::path& widgetsPath() const = 0;

   //-----------------------------------------------------------------------------
   /// \brief		                     get the plugins path
   /// \return  	                     the plugins path, ususally {yadoms_binary_path}/plugins
   //-----------------------------------------------------------------------------
   virtual const std::filesystem::path& pluginsPath() const = 0;

   //-----------------------------------------------------------------------------
   /// \brief		                     get the logs of plugins path
   /// \return  	                     the logs of plugins path, ususally {yadoms_binary_path}/logs/plugins
   //-----------------------------------------------------------------------------
   virtual const std::filesystem::path& pluginsLogPath() const = 0;

   //-----------------------------------------------------------------------------
   /// \brief		                     get the data of plugins path
   /// \return  	                     the plugins data path, ususally {yadoms_binary_path}/data/plugins
   //-----------------------------------------------------------------------------
   virtual const std::filesystem::path& pluginsDataPath() const = 0;

   //-----------------------------------------------------------------------------
   /// \brief		                     get the scripts path
   /// \return  	                     the scripts path, ususally {yadoms_binary_path}/scripts
   //-----------------------------------------------------------------------------
   virtual const std::filesystem::path& scriptsPath() const = 0;

   //-----------------------------------------------------------------------------
   /// \brief		                     get the logs of scripts path
   /// \return  	                     the logs of scripts path, ususally {yadoms_binary_path}/logs/scripts
   //-----------------------------------------------------------------------------
   virtual const std::filesystem::path& scriptsLogPath() const = 0;

   //-----------------------------------------------------------------------------
   /// \brief		                     get the script interpreters path
   /// \return  	                     the script interpreters path, ususally {yadoms_binary_path}/scriptInterpreters
   //-----------------------------------------------------------------------------
   virtual const std::filesystem::path& scriptInterpretersPath() const = 0;

   //-----------------------------------------------------------------------------
   /// \brief		                     get the logs of script interpreters path
   /// \return  	                     the logs of script interpreters path, ususally {yadoms_binary_path}/logs/scriptInterpreters
   //-----------------------------------------------------------------------------
   virtual const std::filesystem::path& scriptInterpretersLogPath() const = 0;

   //--------------------------------------------------------------
   /// \brief	    Get the path of the SQLite database file
   /// \return     Database file path
   /// \note       If not exist, Yadoms will create the file
   //--------------------------------------------------------------
   virtual const std::filesystem::path& databaseSqliteFile() const = 0;

   //--------------------------------------------------------------
   /// \brief	    Get the path of the backups path (folder containing all backup archives)
   /// \return     Backup path
   /// \note       Each backup is stored into this folder.
   //--------------------------------------------------------------
   virtual const std::filesystem::path& backupPath() const = 0;
};

