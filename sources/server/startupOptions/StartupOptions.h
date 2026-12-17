#pragma once

#include "IStartupOptions.h"
#include <cstdint>
#include <functional>
#include <optional>
#include <string>
#include <CLI/App.hpp>

namespace startupOptions
{
   //--------------------------------------------------------------
   /// \brief CStartupOptions Default application options loader (by command line and file)
   /// This loader get each option from :
   /// - the command line first, if not provided
   /// - in config file, if not provided
   /// - the default value
   //--------------------------------------------------------------
   class CStartupOptions final : public IStartupOptions
   {
   public:
      using ConfigLookup = std::function<std::optional<std::string>(const std::string& key)>;

      CStartupOptions() = default;

      CStartupOptions(const CStartupOptions&) = delete;
      CStartupOptions(CStartupOptions&&) = delete;
      CStartupOptions& operator=(const CStartupOptions&) = delete;
      CStartupOptions& operator=(CStartupOptions&&) = delete;

      ~CStartupOptions() override = default;

      //--------------------------------------------------------------
      /// \brief	   Define StartupOptions on a CLI11 app
      /// \param [in,out] app             The CLI11 application
      //--------------------------------------------------------------
      void defineOptions(CLI::App& app);

      //--------------------------------------------------------------
      /// \brief	   Load missing options from an external configuration source
      /// \param [in] lookup              Callback returning an option value for a given key
      //--------------------------------------------------------------
      void loadFromConfiguration(const ConfigLookup& lookup);

      //--------------------------------------------------------------
      // IStartupOptions implementation (see IStartupOptions declaration for details)
      std::string getLogLevel() const override;
      std::filesystem::path getLogPath() const override;
      unsigned short getWebServerPortNumber() const override;
      unsigned short getSslWebServerPortNumber() const override;
      bool getIsWebServerUseHttps() const override;
      std::string getWebServerIpAddress() const override;
      std::string getWebServerInitialPath() const override;
      std::filesystem::path getWebServerHttpsCertificateFile() const override;
      std::filesystem::path getWebServerHttpsPrivateKeyFile() const override;
      EDatabaseEngine getDatabaseEngine() const override;
      std::string getDatabaseSqliteFile() const override;
      std::string getDatabaseSqliteBackupFile() const override;
      std::string getDatabasePostgresqlHost() const override;
      unsigned int getDatabasePostgresqlPort() const override;
      std::string getDatabasePostgresqlDbName() const override;
      std::string getDatabasePostgresqlLogin() const override;
      std::string getDatabasePostgresqlPassword() const override;
      std::optional<std::string> getDatabasePostgresqlHostAddr() const override;
      std::optional<int> getDatabasePostgresqlConnectTimeout() const override;
      std::optional<std::string> getDatabasePostgresqlClientEncoding() const override;
      std::optional<std::string> getDatabasePostgresqlOptions() const override;
      std::optional<int> getDatabasePostgresqlKeepAlives() const override;
      std::optional<int> getDatabasePostgresqlKeepAlivesIdle() const override;
      std::optional<int> getDatabasePostgresqlKeepAlivesInterval() const override;
      std::optional<int> getDatabasePostgresqlKeepAlivesCount() const override;
      std::optional<std::string> getDatabasePostgresqlSslMode() const override;
      std::optional<int> getDatabasePostgresqlRequireSsl() const override;
      std::optional<int> getDatabasePostgresqlSslCompression() const override;
      std::optional<std::string> getDatabasePostgresqlSslCert() const override;
      std::optional<std::string> getDatabasePostgresqlSslKey() const override;
      std::optional<std::string> getDatabasePostgresqlSslRootCert() const override;
      std::optional<std::string> getDatabasePostgresqlSslRevocationList() const override;
      std::optional<std::string> getDatabasePostgresqlRequirePeer() const override;
      std::optional<std::string> getDatabasePostgresqlKerberos() const override;
      std::optional<std::string> getDatabasePostgresqlGssLib() const override;
      std::optional<std::string> getDatabasePostgresqlService() const override;
      std::string getPluginsPath() const override;
      std::string getScriptInterpretersPath() const override;
      bool getNoPasswordFlag() const override;
      bool getIsRunningAsService() const override;
      std::optional<std::string> getProxyHost() const override;
      std::optional<std::uint16_t> getProxyPort() const override;
      std::optional<std::string> getProxyUsername() const override;
      std::optional<std::string> getProxyPassword() const override;
      std::optional<std::string> getProxyBypass() const override;
      std::string getUpdateSiteUri() const override;
      std::string getBackupPath() const override;
      int getDatabaseAcquisitionLifetime() const override;
      bool getDeveloperMode() const override;
      bool getNoWebServerCacheFlag() const override;
      std::string getPython2Path() const override;
      std::string getPython3Path() const override;
      // [END] IStartupOptions implementation
      //--------------------------------------------------------------

   private:
      std::optional<std::string> _logLevel;
      std::optional<std::filesystem::path> _logPath;
      std::optional<unsigned short> _webServerPortNumber;
      std::optional<unsigned short> _sslWebServerPortNumber;
      std::optional<bool> _isWebServerUseHttps;
      std::optional<std::string> _webServerIpAddress;
      std::optional<std::string> _webServerInitialPath;
      std::optional<std::filesystem::path> _webServerHttpsCertificateFile;
      std::optional<std::filesystem::path> _webServerHttpsPrivateKeyFile;
      std::optional<std::string> _databaseEngine;
      std::optional<std::string> _databaseSqliteFile;
      std::optional<std::string> _databaseSqliteBackupFile;
      std::optional<std::string> _databasePostgresqlHost;
      std::optional<unsigned int> _databasePostgresqlPort;
      std::optional<std::string> _databasePostgresqlDbName;
      std::optional<std::string> _databasePostgresqlLogin;
      std::optional<std::string> _databasePostgresqlPassword;
      std::optional<std::string> _databasePostgresqlHostAddr;
      std::optional<int> _databasePostgresqlConnectTimeout;
      std::optional<std::string> _databasePostgresqlClientEncoding;
      std::optional<std::string> _databasePostgresqlOptions;
      std::optional<int> _databasePostgresqlKeepAlives;
      std::optional<int> _databasePostgresqlKeepAlivesIdle;
      std::optional<int> _databasePostgresqlKeepAlivesInterval;
      std::optional<int> _databasePostgresqlKeepAlivesCount;
      std::optional<std::string> _databasePostgresqlSslMode;
      std::optional<int> _databasePostgresqlRequireSsl;
      std::optional<int> _databasePostgresqlSslCompression;
      std::optional<std::string> _databasePostgresqlSslCert;
      std::optional<std::string> _databasePostgresqlSslKey;
      std::optional<std::string> _databasePostgresqlSslRootCert;
      std::optional<std::string> _databasePostgresqlSslRevocationList;
      std::optional<std::string> _databasePostgresqlRequirePeer;
      std::optional<std::string> _databasePostgresqlKerberos;
      std::optional<std::string> _databasePostgresqlGssLib;
      std::optional<std::string> _databasePostgresqlService;
      std::optional<std::string> _pluginsPath;
      std::optional<std::string> _scriptInterpretersPath;
      std::optional<bool> _noPasswordFlag;
      std::optional<bool> _noWebServerCacheFlag;
      std::optional<bool> _allowExternalAccess;
      std::optional<bool> _isRunningAsService;
      std::optional<std::string> _proxyHost;
      std::optional<std::uint16_t> _proxyPort;
      std::optional<std::string> _proxyUsername;
      std::optional<std::string> _proxyPassword;
      std::optional<std::string> _proxyBypass;
      std::optional<std::string> _updateSiteUri;
      std::optional<std::string> _backupPath;
      std::optional<int> _databaseAcquisitionLifetime;
      std::optional<bool> _developerMode;
      std::optional<std::string> _python2Path;
      std::optional<std::string> _python3Path;
   };
}
