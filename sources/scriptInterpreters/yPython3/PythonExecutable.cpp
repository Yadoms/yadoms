#include "stdafx.h"
#include "PythonExecutable.h"
#include "PythonExecutablePath.h"
#include <shared/Executable.h>
#include <shared/Log.h>
#include <shared/versioning/SemVer.h>
#include <regex>
#include <algorithm>

CPythonExecutable::CPythonExecutable(const std::string& pythonForcedPath)
   : m_inSystemPath(false),
     m_found(findPythonDirectory(pythonForcedPath, m_executableDirectory, m_inSystemPath)),
     m_version(readPythonVersion(m_executableDirectory))
{
}

bool CPythonExecutable::found() const
{
   return m_found;
}

std::string CPythonExecutable::version() const
{
   return m_version;
}

bool CPythonExecutable::inSystemPath() const
{
   return m_inSystemPath;
}

std::filesystem::path CPythonExecutable::path() const
{
   return m_executableDirectory / filename();
}

std::string CPythonExecutable::filename() const
{
   return shared::CExecutable::ToFileName(CPythonExecutablePath::getExecutableName());
}

bool CPythonExecutable::findPythonDirectory(const std::string& pythonForcedPath,
                                            std::filesystem::path& pythonDirectory,
                                            bool& inSystemPath)
{
   // First search for path configured in configuration file
   if (!pythonForcedPath.empty())
   {
      // Python path is forced (defined in yadoms.ini), use it in priority
      if (isPythonIn(pythonForcedPath, pythonDirectory, inSystemPath))
         return true;
   }

   // Now try to auto-detect path
   // Retrieve common paths for the system
   const auto commonPaths = CPythonExecutablePath::getCommonPythonPaths();

   if (std::any_of(commonPaths->begin(),
                   commonPaths->end(),
                   [&pythonDirectory, &inSystemPath](const auto& path)
                   {
                      return isPythonIn(path, pythonDirectory, inSystemPath);
                   }))
      return true;

   if (isPythonIn(std::filesystem::path(), pythonDirectory, inSystemPath)) // Empty directory to search in system path
      return true;

   YADOMS_LOG(error) << "Python 3 executable not found";
   return false;
}

bool CPythonExecutable::isPythonIn(const std::filesystem::path& directory,
                                   std::filesystem::path& pythonDirectory,
                                   bool& inSystemPath)
{
   const auto version = readPythonVersion(directory);

   if (!isValidPythonVersion(version))
   {
      YADOMS_LOG(information) << "Python 3 executable not found in " << (directory.empty()
                                                                            ? "the system path"
                                                                            : directory.string());
      return false;
   }
   YADOMS_LOG(information) << "Python 3 executable found in " << (directory.empty()
                                                                     ? "the system path"
                                                                     : directory.string());
   pythonDirectory = directory;
   inSystemPath = directory.empty();
   return true;
}

std::string CPythonExecutable::readPythonVersion(const std::filesystem::path& initialDirectory)
{
   try
   {
      boost::filesystem::path command((initialDirectory / shared::CExecutable::ToFileName(
         CPythonExecutablePath::getExecutableName())).native());
      if (!command.has_parent_path())
      {
         command = boost::process::environment::find_executable(command);
         if (command.empty())
            return std::string();
      }

      boost::asio::io_context ioContext;
      boost::asio::readable_pipe outPipe(ioContext);
      boost::asio::readable_pipe errPipe(ioContext);
      boost::process::process process(ioContext,
                                      command,
                                      {"--version"},
                                      boost::process::process_stdio{{}, outPipe, errPipe});

      std::string output;
      boost::system::error_code ec;
      boost::asio::read(outPipe, boost::asio::dynamic_buffer(output), ec);
      boost::asio::read(errPipe, boost::asio::dynamic_buffer(output), ec);
      process.wait();
      return output;
   }
   catch (const std::exception& ex)
   {
      YADOMS_LOG(information) << "Unable to read Python 3 version, " << ex.what();
      return std::string();
   }
}

bool CPythonExecutable::isValidPythonVersion(const std::string& pythonVersion)
{
   std::smatch matches;
   if (!std::regex_search(pythonVersion, matches, std::regex(R"(Python\s*(3\.\d+.\d+))")) ||
      matches.size() != 2)
      return false;

   try
   {
      static const shared::versioning::CSemVer MinimalExpectedVersion("3.0.0");
      const shared::versioning::CSemVer readVersion(matches[1]);

      return readVersion >= MinimalExpectedVersion;
   }
   catch (const std::exception&)
   {
      YADOMS_LOG(information) << "Invalid Python version " << matches[1];
      return false;
   }
}
