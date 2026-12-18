#include "stdafx.h"
#include "UnixDaemon.h"

#include <CLI/CLI.hpp>

#include <cerrno>
#include <csignal>
#include <cstdlib>
#include <cstring>
#include <fcntl.h>
#include <fstream>
#include <iostream>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

namespace service
{
   namespace
   {
      class CPidFileGuard final
      {
      public:
         explicit CPidFileGuard(std::optional<std::filesystem::path> pidFile)
            : _pidFile(std::move(pidFile))
         {
         }

         CPidFileGuard(const CPidFileGuard&) = delete;
         CPidFileGuard& operator=(const CPidFileGuard&) = delete;

         ~CPidFileGuard()
         {
            if (_pidFile)
            {
               std::error_code ec;
               std::filesystem::remove(*_pidFile, ec);
            }
         }

      private:
         std::optional<std::filesystem::path> _pidFile;
      };

      bool daemonize(const SUnixDaemonOptions& options)
      {
         const pid_t pid = fork();
         if (pid < 0)
         {
            std::cerr << "Failed to fork daemon process: " << std::strerror(errno) << "\n";
            return false;
         }
         if (pid > 0)
            _exit(EXIT_SUCCESS);

         if (setsid() < 0)
         {
            std::cerr << "Failed to create new session (setsid): " << std::strerror(errno) << "\n";
            return false;
         }

         std::signal(SIGHUP, SIG_IGN);

         const pid_t pid2 = fork();
         if (pid2 < 0)
            _exit(EXIT_FAILURE);
         if (pid2 > 0)
            _exit(EXIT_SUCCESS);

         if (options.umask)
            ::umask(static_cast<mode_t>(*options.umask));

         const int devNull = open("/dev/null", O_RDWR);
         if (devNull >= 0)
         {
            dup2(devNull, STDIN_FILENO);
            dup2(devNull, STDOUT_FILENO);
            dup2(devNull, STDERR_FILENO);
            if (devNull > STDERR_FILENO)
               close(devNull);
         }

         if (options.pidFile)
         {
            if (options.pidFile->has_parent_path())
            {
               std::error_code ec;
               std::filesystem::create_directories(options.pidFile->parent_path(), ec);
            }
            std::ofstream pidStream(*options.pidFile, std::ios::trunc);
            if (!pidStream.is_open())
            {
               std::cerr << "Failed to write pidfile '" << options.pidFile->string() << "'\n";
               return false;
            }
            pidStream << getpid() << "\n";
         }

         return true;
      }
   } // namespace

   void defineUnixDaemonOptions(CLI::App& app,
                                SUnixDaemonOptions& options)
   {
      app.add_flag("--daemon", options.daemon, "Run Yadoms as a background daemon");
      app.add_option("--pidfile", options.pidFile, "Write daemon PID to specified file")
         ->type_name("path");
      app.add_option_function<std::string>(
            "--umask",
            [&options](const std::string& value)
            {
               std::size_t pos = 0;
               const unsigned long parsed = std::stoul(value, &pos, 8);
               if (pos != value.size())
                  throw CLI::ValidationError("--umask", "Invalid octal umask: " + value);
               options.umask = static_cast<unsigned int>(parsed);
            },
            "Set file mode creation mask (octal) when running as daemon")
         ->type_name("mask");
   }

   int runUnixDaemon(const SUnixDaemonOptions& options,
                     const RunCallback& runCallback)
   {
      if (options.daemon)
      {
         if (!daemonize(options))
            return EXIT_FAILURE;
      }

      CPidFileGuard pidGuard(options.daemon ? options.pidFile : std::nullopt);
      return runCallback ? runCallback(options.daemon, []() {}) : EXIT_FAILURE;
   }
} // namespace service
