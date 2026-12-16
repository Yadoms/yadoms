#include "stdafx.h"
#include "StartupOptions.h"
#include <CLI/CLI.hpp>
#include <regex>
#include <set>

using namespace startupOptions;

CStartupOptions::CStartupOptions(Poco::Util::AbstractConfiguration& configContainer)
   : m_configContainer(configContainer)
{
}

void CStartupOptions::defineOptions(CLI::App& app)
{
   const auto ipValidator = CLI::Validator(
      [](const std::string& value) -> std::string
      {
         static const std::regex ipRegex(
            R"(^(25[0-5]|2[0-4][0-9]|[01]?[0-9][0-9]?)\.(25[0-5]|2[0-4][0-9]|[01]?[0-9][0-9]?)\.(25[0-5]|2[0-4][0-9]|[01]?[0-9][0-9]?)\.(25[0-5]|2[0-4][0-9]|[01]?[0-9][0-9]?)$)");
         if (!std::regex_match(value, ipRegex))
            return "Invalid IPv4 address: " + value;
         return {};
      },
      "IPv4");

   //use separator as variable, because toAllString expect a reference
   const std::string separator = ", ";
   const std::string allDbEngines = EDatabaseEngine::toAllString(separator);

   const auto dbEngineValidator = CLI::Validator(
      [allDbEngines](const std::string& value) -> std::string
      {
         if (!EDatabaseEngine::isDefined(value))
            return "Invalid database engine '" + value + "'. Accepted values are: " + allDbEngines;
         return {};
      },
      "ENGINE");

   app.add_option_function<int>(
         "-p,--port",
         [this](const int& value) { m_configContainer.setInt("server.port", value); },
         "set the web server port number")
      ->type_name("port")
      ->check(CLI::Range(1, 65535));

   app.add_option_function<std::string>(
         "-i,--webServerIp",
         [this](const std::string& value) { m_configContainer.setString("server.ip", value); },
         "Use a specific web server ip address. Use 0.0.0.0 to accepts connections via all interfaces.")
      ->type_name("ip")
      ->check(ipValidator);

   app.add_option_function<std::string>(
         "-w,--webServerPath",
         [this](const std::string& value) { m_configContainer.setString("server.www", value); },
         "Use a specific path for web server")
      ->type_name("www")
      ->check(CLI::ExistingPath);

   app.add_flag_callback(
      "-N,--noWebServerCache",
      [this]() { m_configContainer.setBool("server.noWebServerCache", true); },
      "Disable the WebServer cache feature.");

   app.add_flag_callback(
      "--allowExternalAccess",
      [this]() { m_configContainer.setBool("server.allowExternalAccess", true); },
      "Allow external access (required for mobile app access)");

   app.add_option_function<std::string>(
         "-l,--logLevel",
         [this](const std::string& value) { m_configContainer.setString("server.logLevel", value); },
         "set log level, accepted values are : none, fatal, critical, error, warning, notice, information, debug, trace")
      ->type_name("level")
      ->check(CLI::IsMember(std::set<std::string>{
         "none", "trace", "debug", "notice", "information", "warning", "error", "fatal", "critical"
      }));

   app.add_option_function<std::string>(
         "--logPath",
         [this](const std::string& value) { m_configContainer.setString("server.logPath", value); },
         "Use a specific path for logs")
      ->type_name("logPath");

   app.add_option_function<std::string>(
         "-E,--databaseEngine",
         [this](const std::string& value) { m_configContainer.setString("server.databaseEngine", value); },
         "Choose database engine, accepted values are : " + allDbEngines)
      ->type_name("engine")
      ->check(dbEngineValidator);

   app.add_option_function<std::string>(
         "-D,--databaseSqliteFile",
         [this](const std::string& value) { m_configContainer.setString("server.sqlite.databasePath", value); },
         "Use a specific database file (only for sqlite database)")
      ->type_name("file");

   app.add_option_function<std::string>(
         "-B,--databaseSqliteBackupFile",
         [this](const std::string& value) { m_configContainer.setString("server.sqlite.databaseBackupPath", value); },
         "Choose the database backup file (only for sqlite database)")
      ->type_name("backupFile");

   app.add_option_function<std::string>(
         "--databasePostgresqlHost",
         [this](const std::string& value) { m_configContainer.setString("server.pgsql.host", value); },
         "Specify PotgreSQL database host (only for postgresql database). Name of host to connect to. If this begins with a slash, it specifies Unix-domain communication rather than TCP/IP communication; the value is the name of the directory in which the socket file is stored. The default behavior when host is not specified is to connect to a Unix-domain socket in /tmp (or whatever socket directory was specified when PostgreSQL was built). On machines without Unix-domain sockets, the default is to connect to localhost.")
      ->type_name("pgHost");

   app.add_option_function<std::string>(
         "--databasePostgresqlHostAddr",
         [this](const std::string& value) { m_configContainer.setString("server.pgsql.hostaddr", value); },
         "Specify PotgreSQL database hostaddr (only for postgresql database). Numeric IP address of host to connect to. This should be in the standard IPv4 address format, e.g., 172.28.40.9. If your machine supports IPv6, you can also use those addresses. TCP/IP communication is always used when a nonempty string is specified for this parameter.Using hostaddr instead of host allows the application to avoid a host name look-up, which might be important in applications with time constraints. However, a host name is required for Kerberos, GSSAPI, or SSPI authentication methods, as well as for verify-full SSL certificate verification. The following rules are used:\n  1/If host is specified without hostaddr, a host name lookup occurs.\n  2/ If hostaddr is specified without host, the value for hostaddr gives the server network address.The connection attempt will fail if the authentication method requires a host name.\n  3/ If both host and hostaddr are specified, the value for hostaddr gives the server network address.The value for host is ignored unless the authentication method requires it, in which case it will be used as the host name.\nNote that authentication is likely to fail if host is not the name of the server at network address hostaddr.Also, note that host rather than hostaddr is used to identify the connection in ~/ .pgpass(see https://www.postgresql.org/docs/9.3/static/libpq-pgpass.html ).\nWithout either a host name or host address, libpq will connect using a local Unix - domain socket; or on machines without Unix - domain sockets, it will attempt to connect to localhost.")
      ->type_name("pgHostAddr");

   app.add_option_function<int>(
         "--databasePostgresqlPort",
         [this](const int& value) { m_configContainer.setInt("server.pgsql.port", value); },
         "Specify PotgreSQL database port (only for postgresql database). Port number to connect to at the server host, or socket file name extension for Unix-domain connections.")
      ->type_name("pgPort")
      ->check(CLI::Range(1, 65535));

   app.add_option_function<std::string>(
         "--databasePostgresqlDbName",
         [this](const std::string& value) { m_configContainer.setString("server.pgsql.dbname", value); },
         "Specify PotgreSQL database name (only for postgresql database). The database name. Defaults to be the same as the user name. In certain contexts, the value is checked for extended formats; see https://www.postgresql.org/docs/9.3/static/libpq-connect.html#LIBPQ-CONNSTRING for more details on those.")
      ->type_name("pgName");

   app.add_option_function<std::string>(
         "--databasePostgresqlDbLogin",
         [this](const std::string& value) { m_configContainer.setString("server.pgsql.login", value); },
         "Specify PotgreSQL database login (only for postgresql database). PostgreSQL user name to connect as. Defaults to be the same as the operating system name of the user running the application.")
      ->type_name("pgLogin");

   app.add_option_function<std::string>(
         "--databasePostgresqlDbPassword",
         [this](const std::string& value) { m_configContainer.setString("server.pgsql.password", value); },
         "Specify PotgreSQL database password (only for postgresql database). Password to be used if the server demands password authentication.")
      ->type_name("pgPassword");

   app.add_option_function<int>(
         "--databasePostgresqlDbConnectTimeout",
         [this](const int& value) { m_configContainer.setInt("server.pgsql.connect-timeout", value); },
         "Specify PotgreSQL database connection timeout (only for postgresql database). Maximum wait for connection, in seconds (write as a decimal integer string). Zero or not specified means wait indefinitely. It is not recommended to use a timeout of less than 2 seconds.")
      ->type_name("pgConnectTimeout")
      ->check(CLI::Range(0, 2147483647));

   app.add_option_function<std::string>(
         "--databasePostgresqlDbClientEncoding",
         [this](const std::string& value) { m_configContainer.setString("server.pgsql.client-encoding", value); },
         "Specify PotgreSQL database client encoding (only for postgresql database). This sets the client_encoding configuration parameter for this connection. In addition to the values accepted by the corresponding server option, you can use auto to determine the right encoding from the current locale in the client (LC_CTYPE environment variable on Unix systems).")
      ->type_name("pgClientEncoding");

   app.add_option_function<std::string>(
         "--databasePostgresqlDbOptions",
         [this](const std::string& value) { m_configContainer.setString("server.pgsql.options", value); },
         "Specify PotgreSQL database command line options (only for postgresql database). Adds command-line options to send to the server at run-time. For example, setting this to -c geqo=off sets the session's value of the geqo parameter to off. For a detailed discussion of the available options, consult https://www.postgresql.org/docs/9.3/static/runtime-config.html")
      ->type_name("pgOptions");

   app.add_option_function<int>(
         "--databasePostgresqlDbKeepAlives",
         [this](const int& value) { m_configContainer.setInt("server.pgsql.keep-alives", value); },
         "Specify PotgreSQL database keep alives (only for postgresql database). Controls whether client-side TCP keepalives are used. The default value is 1, meaning on, but you can change this to 0, meaning off, if keepalives are not wanted. This parameter is ignored for connections made via a Unix-domain socket.")
      ->type_name("pgKeepAlives")
      ->check(CLI::Range(0, 1));

   app.add_option_function<int>(
         "--databasePostgresqlDbKeepAlivesIdle",
         [this](const int& value) { m_configContainer.setInt("server.pgsql.keep-alives-idle", value); },
         "Specify PotgreSQL database keep alives idle time (only for postgresql database). Controls the number of seconds of inactivity after which TCP should send a keepalive message to the server. A value of zero uses the system default. This parameter is ignored for connections made via a Unix-domain socket, or if keepalives are disabled. It is only supported on systems where the TCP_KEEPIDLE or TCP_KEEPALIVE socket option is available, and on Windows; on other systems, it has no effect.")
      ->type_name("pgKeepAlivesIdle")
      ->check(CLI::Range(0, 2147483647));

   app.add_option_function<int>(
         "--databasePostgresqlDbKeepAlivesInterval",
         [this](const int& value) { m_configContainer.setInt("server.pgsql.keep-alives-interval", value); },
         "Specify PotgreSQL database keep alives interval time (only for postgresql database). Controls the number of seconds after which a TCP keepalive message that is not acknowledged by the server should be retransmitted. A value of zero uses the system default. This parameter is ignored for connections made via a Unix-domain socket, or if keepalives are disabled. It is only supported on systems where the TCP_KEEPINTVL socket option is available, and on Windows; on other systems, it has no effect.")
      ->type_name("pgKeepAlivesInterval")
      ->check(CLI::Range(0, 2147483647));

   app.add_option_function<int>(
         "--databasePostgresqlDbKeepAlivesCount",
         [this](const int& value) { m_configContainer.setInt("server.pgsql.keep-alives-count", value); },
         "Specify PotgreSQL database keep alives interval time (only for postgresql database). Controls the number of TCP keepalives that can be lost before the client's connection to the server is considered dead. A value of zero uses the system default. This parameter is ignored for connections made via a Unix-domain socket, or if keepalives are disabled. It is only supported on systems where the TCP_KEEPCNT socket option is available; on other systems, it has no effect.")
      ->type_name("pgKeepAlivesCount")
      ->check(CLI::Range(0, 2147483647));

   app.add_option_function<std::string>(
         "--databasePostgresqlDbSslMode",
         [this](const std::string& value) { m_configContainer.setString("server.pgsql.ssl-mode", value); },
         "Specify PotgreSQL database ssl mode (only for postgresql database). This option determines whether or with what priority a secure SSL TCP/IP connection will be negotiated with the server. There are six modes:\n  disable : only try a non - SSL connection\n  allow : first try a non - SSL connection; if that fails, try an SSL connection\n  prefer(default) : first try an SSL connection; if that fails, try a non - SSL connection\n  require : only try an SSL connection.If a root CA file is present, verify the certificate in the same way as if verify-ca was specified\n  verify-ca : only try an SSL connection, and verify that the server certificate is issued by a trusted certificate authority(CA)\n  verify-full : only try an SSL connection, verify that the server certificate is issued by a trusted CA and that the server host name matches that in the certificate\n\nSee https://www.postgresql.org/docs/9.3/static/libpq-ssl.html for a detailed description of how these options work.\n\nsslmode is ignored for Unix domain socket communication.If PostgreSQL is compiled without SSL support, using options require, verify - ca, or verify - full will cause an error, while options allow and prefer will be accepted but libpq will not actually attempt an SSL connection.")
      ->type_name("pgSslMode")
      ->check(CLI::IsMember(std::set<std::string>{"", "disable", "allow", "prefer", "require", "verify-ca", "verify-full"}));

   app.add_option_function<int>(
         "--databasePostgresqlDbRequireSsl",
         [this](const int& value) { m_configContainer.setInt("server.pgsql.require-ssl", value); },
         "Specify PotgreSQL databaserequire ssl (only for postgresql database). If set to 1, an SSL connection to the server is required (this is equivalent to sslmode require). libpq will then refuse to connect if the server does not accept an SSL connection. If set to 0 (default), libpq will negotiate the connection type with the server (equivalent to sslmode prefer). This option is only available if PostgreSQL is compiled with SSL support.")
      ->type_name("pgRequireSsl")
      ->check(CLI::Range(0, 1));

   app.add_option_function<int>(
         "--databasePostgresqlDbSslCompression",
         [this](const int& value) { m_configContainer.setInt("server.pgsql.ssl-compression", value); },
         "Specify PotgreSQL database use ssl compression (only for postgresql database). If set to 1 (default), data sent over SSL connections will be compressed (this requires OpenSSL version 0.9.8 or later). If set to 0, compression will be disabled (this requires OpenSSL 1.0.0 or later). This parameter is ignored if a connection without SSL is made, or if the version of OpenSSL used does not support it.\n\nCompression uses CPU time, but can improve throughput if the network is the bottleneck.Disabling compression can improve response time and throughput if CPU performance is the limiting factor.")
      ->type_name("pgSslCompression")
      ->check(CLI::Range(0, 1));

   app.add_option_function<std::string>(
         "--databasePostgresqlDbSslcert",
         [this](const std::string& value) { m_configContainer.setString("server.pgsql.ssl-cert", value); },
         "Specify PotgreSQL database ssl certificate name (only for postgresql database). This parameter specifies the file name of the client SSL certificate, replacing the default ~/.postgresql/postgresql.crt. This parameter is ignored if an SSL connection is not made.")
      ->type_name("pgSslcert");

   app.add_option_function<std::string>(
         "--databasePostgresqlDbSslkey",
         [this](const std::string& value) { m_configContainer.setString("server.pgsql.ssl-key", value); },
         "Specify PotgreSQL database ssl certificate key (only for postgresql database). This parameter specifies the location for the secret key used for the client certificate. It can either specify a file name that will be used instead of the default ~/.postgresql/postgresql.key, or it can specify a key obtained from an external 'engine' (engines are OpenSSL loadable modules). An external engine specification should consist of a colon-separated engine name and an engine-specific key identifier. This parameter is ignored if an SSL connection is not made.")
      ->type_name("pgSslkey");

   app.add_option_function<std::string>(
         "--databasePostgresqlDbSslRootCert",
         [this](const std::string& value) { m_configContainer.setString("server.pgsql.ssl-root", value); },
         "Specify PotgreSQL database ssl root certificate (only for postgresql database). This parameter specifies the name of a file containing SSL certificate authority (CA) certificate(s). If the file exists, the server's certificate will be verified to be signed by one of these authorities. The default is ~/.postgresql/root.crt.")
      ->type_name("pgSslRootCertificate");

   app.add_option_function<std::string>(
         "--databasePostgresqlDbSslRevocationList",
         [this](const std::string& value) { m_configContainer.setString("server.pgsql.ssl-revocation", value); },
         "Specify PotgreSQL database ssl certificate revocation list filename (only for postgresql database). This parameter specifies the file name of the SSL certificate revocation list (CRL). Certificates listed in this file, if it exists, will be rejected while attempting to authenticate the server's certificate. The default is ~/.postgresql/root.crl.")
      ->type_name("pgSslRevocationList");

   app.add_option_function<std::string>(
         "--databasePostgresqlDbRequirePeer",
         [this](const std::string& value) { m_configContainer.setString("server.pgsql.require-peer", value); },
         "Specify PotgreSQL database require peer (only for postgresql database). This parameter specifies the operating-system user name of the server, for example requirepeer=postgres. When making a Unix-domain socket connection, if this parameter is set, the client checks at the beginning of the connection that the server process is running under the specified user name; if it is not, the connection is aborted with an error. This parameter can be used to provide server authentication similar to that available with SSL certificates on TCP/IP connections. (Note that if the Unix-domain socket is in /tmp or another publicly writable location, any user could start a server listening there. Use this parameter to ensure that you are connected to a server run by a trusted user.) This option is only supported on platforms for which the peer authentication method is implemented; see https://www.postgresql.org/docs/9.3/static/auth-methods.html#AUTH-PEER")
      ->type_name("pgRequirePeer");

   app.add_option_function<std::string>(
         "--databasePostgresqlDbKerberos",
         [this](const std::string& value) { m_configContainer.setString("server.pgsql.kerberos", value); },
         "Specify PotgreSQL database kerberos authentication service (only for postgresql database). Kerberos service name to use when authenticating with Kerberos 5 or GSSAPI. This must match the service name specified in the server configuration for Kerberos authentication to succeed. (See also https://www.postgresql.org/docs/9.3/static/auth-methods.html#KERBEROS-AUTH and https://www.postgresql.org/docs/9.3/static/auth-methods.html#GSSAPI-AUTH)")
      ->type_name("pgKerberos");

   app.add_option_function<std::string>(
         "--databasePostgresqlDbGsslib",
         [this](const std::string& value) { m_configContainer.setString("server.pgsql.gss-lib", value); },
         "Specify PotgreSQL database gss library (only for postgresql database). GSS library to use for GSSAPI authentication. Only used on Windows. Set to gssapi to force libpq to use the GSSAPI library for authentication instead of the default SSPI.")
      ->type_name("pgGsslib");

   app.add_option_function<std::string>(
         "--databasePostgresqlDbService",
         [this](const std::string& value) { m_configContainer.setString("server.pgsql.service", value); },
         "Specify PotgreSQL database service (only for postgresql database). Service name to use for additional parameters. It specifies a service name in pg_service.conf that holds additional connection parameters. This allows applications to specify only a service name so connection parameters can be centrally maintained. See https://www.postgresql.org/docs/9.3/static/libpq-pgservice.html")
      ->type_name("pgService");

   app.add_flag_callback(
      "-n,--noPassword",
      [this]() { m_configContainer.setBool("server.noPassword", true); },
      "Skip password authentication for this instance");

   app.add_option_function<std::string>(
         "--proxyHost",
         [this](const std::string& value) { m_configContainer.setString("server.proxy.host", value); },
         "Proxy server host name or IP address.")
      ->type_name("proxyHost");

   app.add_option_function<int>(
         "--proxyPort",
         [this](const int& value) { m_configContainer.setInt("server.proxy.port", value); },
         "Proxy server TCP port")
      ->type_name("proxyPort")
      ->check(CLI::Range(1, 65535));

   app.add_option_function<std::string>(
         "--proxyUsername",
         [this](const std::string& value) { m_configContainer.setString("server.proxy.username", value); },
         "Proxy server username")
      ->type_name("proxyUsername");

   app.add_option_function<std::string>(
         "--proxyPassword",
         [this](const std::string& value) { m_configContainer.setString("server.proxy.password", value); },
         "Proxy server password")
      ->type_name("proxyPassword");

   app.add_option_function<std::string>(
         "--proxyBypass",
         [this](const std::string& value) { m_configContainer.setString("server.proxy.bypass", value); },
         R"(A regular expression defining hosts for which the proxy should be bypassed, e.g. "localhost|127\.0\.0\.1|192\.168\.0\.\d+". Can also be an empty string to disable proxy bypassing.)")
      ->type_name("proxyBypass");

   app.add_option_function<int>(
         "-a,--acquisitionLifetime",
         [this](const int& value) { m_configContainer.setInt("server.acquisitionLifetime", value); },
         "Specify the acquisition lifetime in days.")
      ->type_name("acquisitionLifetime")
      ->check(CLI::Range(0, 3650)); //from 0 (unlimited), to 10 years

   app.add_flag_callback(
      "-d,--developerMode",
      [this]() { m_configContainer.setBool("server.developerMode", true); },
      "Activate the developer mode");

   app.add_option_function<std::string>(
         "--python3Path",
         [this](const std::string& value) { m_configContainer.setString("interpreter/python3.pythonPath", value); },
         "Force the Python3.x path")
      ->type_name("python3Path")
      ->check(CLI::ExistingPath);
}

std::string CStartupOptions::getLogLevel() const
{
   return m_configContainer.getString("server.logLevel", "information");
}

std::filesystem::path CStartupOptions::getLogPath() const
{
   return m_configContainer.getString("server.logPath", "logs");
}

unsigned short CStartupOptions::getWebServerPortNumber() const
{
   return static_cast<unsigned short>(m_configContainer.getUInt("server.port", 8080));
}

unsigned short CStartupOptions::getSslWebServerPortNumber() const
{
   return static_cast<unsigned short>(m_configContainer.getUInt("server.SSLport", 443));
}

bool CStartupOptions::getIsWebServerUseHttps() const
{
   return m_configContainer.getBool("server.useSSL", false);
}

std::string CStartupOptions::getWebServerIpAddress() const
{
   return m_configContainer.getString("server.ip", "0.0.0.0");
}

std::string CStartupOptions::getWebServerInitialPath() const
{
   return m_configContainer.getString("server.www", "www");
}

std::filesystem::path CStartupOptions::getWebServerHttpsCertificateFile() const
{
   return m_configContainer.getString("openSSL.server.certificateFile", {});
}

std::filesystem::path CStartupOptions::getWebServerHttpsPrivateKeyFile() const
{
   return m_configContainer.getString("openSSL.server.privateKeyFile", {});
}

EDatabaseEngine CStartupOptions::getDatabaseEngine() const
{
   return EDatabaseEngine(m_configContainer.getString("server.databaseEngine", EDatabaseEngine::kSqlite.toString()));
}

std::string CStartupOptions::getDatabaseSqliteFile() const
{
   return m_configContainer.getString("server.sqlite.databasePath", "yadoms.db3");
}

std::string CStartupOptions::getDatabaseSqliteBackupFile() const
{
   return m_configContainer.getString("server.sqlite.databaseBackupPath", "yadoms_backup.db3");
}

std::string CStartupOptions::getDatabasePostgresqlHost() const
{
   return m_configContainer.getString("server.pgsql.host", "127.0.0.1");
}

unsigned int CStartupOptions::getDatabasePostgresqlPort() const
{
   return m_configContainer.getUInt("server.pgsql.port", 5432);
}

std::string CStartupOptions::getDatabasePostgresqlDbName() const
{
   return boost::to_lower_copy(m_configContainer.getString("server.pgsql.dbname", "yadoms"));
}

std::string CStartupOptions::getDatabasePostgresqlLogin() const
{
   return m_configContainer.getString("server.pgsql.login", "");
}

std::string CStartupOptions::getDatabasePostgresqlPassword() const
{
   return m_configContainer.getString("server.pgsql.password", "");
}

std::optional<std::string> CStartupOptions::getDatabasePostgresqlHostAddr() const
{
   if (m_configContainer.has("server.pgsql.hostaddr"))
      return m_configContainer.getString("server.pgsql.hostaddr", "");
   return std::nullopt;
}

std::optional<int> CStartupOptions::getDatabasePostgresqlConnectTimeout() const
{
   if (m_configContainer.has("server.pgsql.connect-timeout"))
      return m_configContainer.getInt("server.pgsql.connect-timeout", 60);
   return std::nullopt;
}

std::optional<std::string> CStartupOptions::getDatabasePostgresqlClientEncoding() const
{
   if (m_configContainer.has("server.pgsql.client-encoding"))
      return m_configContainer.getString("server.pgsql.client-encoding", "");
   return std::nullopt;
}

std::optional<std::string> CStartupOptions::getDatabasePostgresqlOptions() const
{
   if (m_configContainer.has("server.pgsql.options"))
      return m_configContainer.getString("server.pgsql.options", "");
   return std::nullopt;
}

std::optional<int> CStartupOptions::getDatabasePostgresqlKeepAlives() const
{
   if (m_configContainer.has("server.pgsql.keep-alives"))
      return m_configContainer.getInt("server.pgsql.keep-alives", 1);
   return std::nullopt;
}

std::optional<int> CStartupOptions::getDatabasePostgresqlKeepAlivesIdle() const
{
   if (m_configContainer.has("server.pgsql.keep-alives-idle"))
      return m_configContainer.getInt("server.pgsql.keep-alives-idle", 0 /* = use system default*/);
   return std::nullopt;
}

std::optional<int> CStartupOptions::getDatabasePostgresqlKeepAlivesInterval() const
{
   if (m_configContainer.has("server.pgsql.keep-alives-interval"))
      return m_configContainer.getInt("server.pgsql.keep-alives-interval", 0 /* = use system default*/);
   return std::nullopt;
}

std::optional<int> CStartupOptions::getDatabasePostgresqlKeepAlivesCount() const
{
   if (m_configContainer.has("server.pgsql.keep-alives-count"))
      return m_configContainer.getInt("server.pgsql.keep-alives-count", 0 /* = use system default*/);
   return std::nullopt;
}

std::optional<std::string> CStartupOptions::getDatabasePostgresqlSslMode() const
{
   if (m_configContainer.has("server.pgsql.ssl-mode"))
      return m_configContainer.getString("server.pgsql.ssl-mode", "prefer");
   return std::nullopt;
}

std::optional<int> CStartupOptions::getDatabasePostgresqlRequireSsl() const
{
   if (m_configContainer.has("server.pgsql.require-ssl"))
      return m_configContainer.getInt("server.pgsql.require-ssl", 0);
   return std::nullopt;
}

std::optional<int> CStartupOptions::getDatabasePostgresqlSslCompression() const
{
   if (m_configContainer.has("server.pgsql.ssl-compression"))
      return m_configContainer.getInt("server.pgsql.ssl-compression", 1);
   return std::nullopt;
}

std::optional<std::string> CStartupOptions::getDatabasePostgresqlSslCert() const
{
   if (m_configContainer.has("server.pgsql.ssl-cert"))
      return m_configContainer.getString("server.pgsql.ssl-cert", "");
   return std::nullopt;
}

std::optional<std::string> CStartupOptions::getDatabasePostgresqlSslKey() const
{
   if (m_configContainer.has("server.pgsql.ssl-key"))
      return m_configContainer.getString("server.pgsql.ssl-key", "");
   return std::nullopt;
}

std::optional<std::string> CStartupOptions::getDatabasePostgresqlSslRootCert() const
{
   if (m_configContainer.has("server.pgsql.ssl-root"))
      return m_configContainer.getString("server.pgsql.ssl-root", "");
   return std::nullopt;
}

std::optional<std::string> CStartupOptions::getDatabasePostgresqlSslRevocationList() const
{
   if (m_configContainer.has("server.pgsql.ssl-revocation"))
      return m_configContainer.getString("server.pgsql.ssl-revocation", "");
   return std::nullopt;
}

std::optional<std::string> CStartupOptions::getDatabasePostgresqlRequirePeer() const
{
   if (m_configContainer.has("server.pgsql.require-peer"))
      return m_configContainer.getString("server.pgsql.require-peer", "");
   return std::nullopt;
}

std::optional<std::string> CStartupOptions::getDatabasePostgresqlKerberos() const
{
   if (m_configContainer.has("server.pgsql.kerberos"))
      return m_configContainer.getString("server.pgsql.kerberos", "");
   return std::nullopt;
}

std::optional<std::string> CStartupOptions::getDatabasePostgresqlGssLib() const
{
   if (m_configContainer.has("server.pgsql.gss-lib"))
      return m_configContainer.getString("server.pgsql.gss-lib", "");
   return std::nullopt;
}

std::optional<std::string> CStartupOptions::getDatabasePostgresqlService() const
{
   if (m_configContainer.has("server.pgsql.service"))
      return m_configContainer.getString("server.pgsql.service", "");
   return std::nullopt;
}

bool CStartupOptions::getNoPasswordFlag() const
{
   return m_configContainer.getBool("server.noPassword", false);
}

bool CStartupOptions::getNoWebServerCacheFlag() const
{
   return m_configContainer.getBool("server.noWebServerCache", false);
}

std::string CStartupOptions::getPluginsPath() const
{
   return m_configContainer.getString("server.pluginsPath", "plugins");
}

std::string CStartupOptions::getScriptInterpretersPath() const
{
   return m_configContainer.getString("server.scriptInterpretersPath", "scriptInterpreters");
}

bool CStartupOptions::getIsRunningAsService() const
{
   return m_configContainer.getBool("application.runAsService", false);
}

std::optional<std::string> CStartupOptions::getProxyHost() const
{
   if (m_configContainer.has("server.proxy.host"))
      return m_configContainer.getString("server.proxy.host", "");
   return std::nullopt;
}

std::optional<std::uint16_t> CStartupOptions::getProxyPort() const
{
   if (m_configContainer.has("server.proxy.port"))
      return static_cast<std::uint16_t>(m_configContainer.getUInt("server.proxy.port", 80));
   //safe cast because server.proxy.port is checked between 1 and 65535
   return std::nullopt;
}

std::optional<std::string> CStartupOptions::getProxyUsername() const
{
   if (m_configContainer.has("server.proxy.username"))
      return m_configContainer.getString("server.proxy.username", "");
   return std::nullopt;
}

std::optional<std::string> CStartupOptions::getProxyPassword() const
{
   if (m_configContainer.has("server.proxy.password"))
      return m_configContainer.getString("server.proxy.password", "");
   return std::nullopt;
}

std::optional<std::string> CStartupOptions::getProxyBypass() const
{
   if (m_configContainer.has("server.proxy.bypass"))
      return m_configContainer.getString("server.proxy.bypass", "");
   return std::nullopt;
}

std::string CStartupOptions::getUpdateSiteUri() const
{
   return m_configContainer.getString("server.updateSite", "http://www.yadoms.com/downloads/update/");
}

std::string CStartupOptions::getBackupPath() const
{
   return m_configContainer.getString("server.backupPath", "backups");
}

int CStartupOptions::getDatabaseAcquisitionLifetime() const
{
   return m_configContainer.getInt("server.acquisitionLifetime", 30);
}

bool CStartupOptions::getDeveloperMode() const
{
   return m_configContainer.getBool("server.developerMode", false);
}

std::string CStartupOptions::getPython2Path() const
{
   return m_configContainer.getString("interpreter/python2.pythonPath", std::string());
}

std::string CStartupOptions::getPython3Path() const
{
   return m_configContainer.getString("interpreter/python3.pythonPath", std::string());
}
