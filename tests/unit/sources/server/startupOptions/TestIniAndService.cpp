#include "stdafx.h"
#include <boost/test/unit_test.hpp>

#include <filesystem>
#include <fstream>
#include <CLI/CLI.hpp>

#include "../../../../sources/server/IniFile.h"
#include "service/ServiceManager.h"

BOOST_AUTO_TEST_SUITE(TestIniAndService)

BOOST_AUTO_TEST_CASE(IniFile_ParsesSectionsCommentsAndVariables)
{
   const auto tempDir = std::filesystem::temp_directory_path() / "yadoms_test_ini";
   std::filesystem::create_directories(tempDir);
   const auto iniPath = tempDir / "yadoms.ini";

   {
      std::ofstream out(iniPath, std::ios::binary);
      // UTF-8 BOM + INI content
      out << "\xEF\xBB\xBF"
          << "; Comment line\n"
          << "# Hash comment\n"
          << "\n"
          << "[server]\n"
          << "port = 8085\n"
          << "ip=127.0.0.1\n"
          << ";commented = 9999\n"
          << "\n"
          << "[openSSL]\n"
          << "server.certificateFile = ${application.configDir}/cert.pem\n"
          << "server.privateKeyFile = ${application.dir}/key.pem\n"
          << "\n"
          << "[interpreter/python3]\n"
          << "pythonPath = /usr/bin/python3\n";
   }

   CIniFile ini;
   BOOST_REQUIRE(ini.load(iniPath, tempDir));

   BOOST_CHECK_EQUAL(ini.get("server.port").value_or(""), "8085");
   BOOST_CHECK_EQUAL(ini.get("server.ip").value_or(""), "127.0.0.1");
   BOOST_CHECK(!ini.get("server.commented").has_value());
   BOOST_CHECK_EQUAL(std::filesystem::path(ini.get("openSSL.server.certificateFile").value_or("")).lexically_normal(),
                     (tempDir / "cert.pem").lexically_normal());
   BOOST_CHECK_EQUAL(std::filesystem::path(ini.get("openSSL.server.privateKeyFile").value_or("")).lexically_normal(),
                     (tempDir / "key.pem").lexically_normal());
   BOOST_CHECK_EQUAL(ini.get("interpreter/python3.pythonPath").value_or(""), "/usr/bin/python3");
   BOOST_CHECK(!ini.get("missing.key").has_value());

   std::error_code ec;
   std::filesystem::remove_all(tempDir, ec);
}

BOOST_AUTO_TEST_CASE(IniFile_MissingFileReturnsFalse)
{
   CIniFile ini;
   BOOST_CHECK(!ini.load(std::filesystem::temp_directory_path() / "does_not_exist_yadoms.ini",
                         std::filesystem::temp_directory_path()));
}

BOOST_AUTO_TEST_CASE(ServiceManager_NormalizeColonSyntax)
{
   const std::vector<std::string> raw = {
      "yadoms.exe",
      "--registerService",
      "--displayName:Yadoms",
      "--startup:automatic",
      "--description:Home Automation",
      "--pidfile:/var/run/yadoms.pid",
      "--umask:022",
      "--port=8080"
   };

   const auto normalized = CServiceManager::normalizeServiceArguments(raw);
   BOOST_REQUIRE_EQUAL(normalized.size(), raw.size());
   BOOST_CHECK_EQUAL(normalized[0], "yadoms.exe");
   BOOST_CHECK_EQUAL(normalized[1], "--registerService");
   BOOST_CHECK_EQUAL(normalized[2], "--displayName=Yadoms");
   BOOST_CHECK_EQUAL(normalized[3], "--startup=automatic");
   BOOST_CHECK_EQUAL(normalized[4], "--description=Home Automation");
   BOOST_CHECK_EQUAL(normalized[5], "--pidfile=/var/run/yadoms.pid");
   BOOST_CHECK_EQUAL(normalized[6], "--umask=022");
   BOOST_CHECK_EQUAL(normalized[7], "--port=8080");
}

BOOST_AUTO_TEST_CASE(ServiceManager_DefineAndParseOptions)
{
   CLI::App app("ServiceTest");
   SServiceOptions opts;
   CServiceManager::defineOptions(app, opts);

#ifdef _WIN32
   const std::vector<std::string> raw = {
      "yadoms.exe",
      "--registerService",
      "--displayName:Yadoms",
      "--startup:automatic"
   };
   const auto normalized = CServiceManager::normalizeServiceArguments(raw);
   std::vector<const char*> argv;
   for (const auto& s : normalized)
      argv.push_back(s.c_str());

   app.parse(static_cast<int>(argv.size()), argv.data());
   BOOST_CHECK(opts.registerService);
   BOOST_CHECK(!opts.unregisterService);
   BOOST_CHECK_EQUAL(opts.displayName, "Yadoms");
   BOOST_CHECK_EQUAL(opts.startup, "automatic");
#else
   const std::vector<std::string> raw = {
      "yadoms",
      "--daemon",
      "--pidfile:/tmp/yadoms.pid",
      "--umask:027"
   };
   const auto normalized = CServiceManager::normalizeServiceArguments(raw);
   std::vector<const char*> argv;
   for (const auto& s : normalized)
      argv.push_back(s.c_str());

   app.parse(static_cast<int>(argv.size()), argv.data());
   BOOST_CHECK(opts.daemon);
   BOOST_REQUIRE(opts.pidFile.has_value());
   BOOST_CHECK_EQUAL(opts.pidFile->string(), "/tmp/yadoms.pid");
   BOOST_REQUIRE(opts.umask.has_value());
   BOOST_CHECK_EQUAL(*opts.umask, 027u);
#endif
}

BOOST_AUTO_TEST_SUITE_END()
