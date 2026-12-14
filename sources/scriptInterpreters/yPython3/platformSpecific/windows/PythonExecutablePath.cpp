#include "stdafx.h"
#include "PythonExecutablePath.h"

const std::string CPythonExecutablePath::PyLauncher32BitPath("SOFTWARE\\Python\\PyLauncher");
const std::string CPythonExecutablePath::PyLauncher64BitPath("SOFTWARE\\Wow6432Node\\Python\\PyLauncher");
const std::string CPythonExecutablePath::PythonCore32BitPath("SOFTWARE\\Python\\PythonCore");
const std::string CPythonExecutablePath::PythonCore64BitPath("SOFTWARE\\Wow6432Node\\Python\\PythonCore");
const std::string CPythonExecutablePath::Python37StandardPath("C:\\python37");
const std::string CPythonExecutablePath::InstallDir("InstallDir");
const std::string CPythonExecutablePath::InstallPath("InstallPath");

boost::shared_ptr<std::vector<boost::filesystem::path>> CPythonExecutablePath::getCommonPythonPaths()
{
   auto paths = boost::make_shared<std::vector<boost::filesystem::path>>();
   try
   {
      getPyLauncherPath(HKEY_LOCAL_MACHINE, paths);
      getPyLauncherPath(HKEY_CURRENT_USER, paths);

      getPythonCorePath(HKEY_LOCAL_MACHINE, paths);
      getPythonCorePath(HKEY_CURRENT_USER, paths);

      //try another standard path
      paths->emplace_back(Python37StandardPath);

      // Remove duplicates
      std::sort(paths->begin(), paths->end());
      paths->erase(std::unique(paths->begin(), paths->end()), paths->end());
   }
   catch (std::exception&)
   {
   }

   return paths;
}

const std::string& CPythonExecutablePath::getExecutableName()
{
   static const std::string ExecutableName("python"); //without extension
   return ExecutableName;
}

void CPythonExecutablePath::getPyLauncherPath(HKEY hKey,
                                              boost::shared_ptr<std::vector<boost::filesystem::path>> paths)
{
   HKEY winRegistryKey32Bit = nullptr;
   if (RegOpenKeyExA(hKey, PyLauncher32BitPath.c_str(), 0, KEY_READ, &winRegistryKey32Bit) == ERROR_SUCCESS)
   {
      fillPythonPath(winRegistryKey32Bit, paths);
      RegCloseKey(winRegistryKey32Bit);
   }

   HKEY winRegistryKey64Bit = nullptr;
   if (RegOpenKeyExA(hKey, PyLauncher64BitPath.c_str(), 0, KEY_READ, &winRegistryKey64Bit) == ERROR_SUCCESS)
   {
      fillPythonPath(winRegistryKey64Bit, paths);
      RegCloseKey(winRegistryKey64Bit);
   }
}

void CPythonExecutablePath::fillPythonPath(HKEY hKey,
                                           boost::shared_ptr<std::vector<boost::filesystem::path>> paths,
                                           const bool defaultInstallDir)
{
   DWORD dataType = 0;
   DWORD dataSize = 0;
   const char* valueName = defaultInstallDir ? InstallDir.c_str() : nullptr;

   if (RegQueryValueExA(hKey, valueName, nullptr, &dataType, nullptr, &dataSize) == ERROR_SUCCESS &&
       (dataType == REG_SZ || dataType == REG_EXPAND_SZ) &&
       dataSize > 0)
   {
      std::string pythonPath(dataSize, '\0');
      if (RegQueryValueExA(hKey, valueName, nullptr, &dataType, reinterpret_cast<LPBYTE>(&pythonPath[0]), &dataSize) == ERROR_SUCCESS)
      {
         while (!pythonPath.empty() && pythonPath.back() == '\0')
            pythonPath.pop_back();

         if (dataType == REG_EXPAND_SZ && !pythonPath.empty())
         {
            const DWORD expandedSize = ExpandEnvironmentStringsA(pythonPath.c_str(), nullptr, 0);
            if (expandedSize > 0)
            {
               std::string expandedPath(expandedSize, '\0');
               if (ExpandEnvironmentStringsA(pythonPath.c_str(), &expandedPath[0], expandedSize) > 0)
               {
                  while (!expandedPath.empty() && expandedPath.back() == '\0')
                     expandedPath.pop_back();
                  pythonPath = std::move(expandedPath);
               }
            }
         }

         if (!pythonPath.empty())
            paths->emplace_back(pythonPath);
      }
   }
}

void CPythonExecutablePath::getPythonCorePath(HKEY hKey,
                                              boost::shared_ptr<std::vector<boost::filesystem::path>> paths)
{
   HKEY pythonCoreKey = nullptr;
   if (RegOpenKeyExA(hKey, PythonCore32BitPath.c_str(), 0, KEY_READ, &pythonCoreKey) == ERROR_SUCCESS)
   {
      getPythonCorePath(pythonCoreKey, hKey, paths);
      RegCloseKey(pythonCoreKey);
   }
   else if (RegOpenKeyExA(hKey, PythonCore64BitPath.c_str(), 0, KEY_READ, &pythonCoreKey) == ERROR_SUCCESS)
   {
      getPythonCorePath(pythonCoreKey, hKey, paths);
      RegCloseKey(pythonCoreKey);
   }
}

void CPythonExecutablePath::getPythonCorePath(HKEY pythonCoreKey,
                                              HKEY rootKey,
                                              boost::shared_ptr<std::vector<boost::filesystem::path>> paths)
{
   DWORD index = 0;
   char subKeyName[256];
   DWORD subKeyNameLength = sizeof(subKeyName);

   while (RegEnumKeyExA(pythonCoreKey, index, subKeyName, &subKeyNameLength, nullptr, nullptr, nullptr, nullptr) == ERROR_SUCCESS)
   {
      const std::string installedPythonVersion(subKeyName, subKeyNameLength);
      if (!installedPythonVersion.empty())
      {
         fillPythonPathByPyCore(rootKey, PythonCore32BitPath, installedPythonVersion, paths);
         fillPythonPathByPyCore(rootKey, PythonCore64BitPath, installedPythonVersion, paths);
      }

      ++index;
      subKeyNameLength = sizeof(subKeyName);
   }
}

void CPythonExecutablePath::fillPythonPathByPyCore(HKEY hKey,
                                                   const std::string& subKey,
                                                   const std::string& installedPythonVersion,
                                                   boost::shared_ptr<std::vector<boost::filesystem::path>> paths)
{
   const std::string versionKeyPath = subKey + "\\" + installedPythonVersion;

   HKEY installDirKey = nullptr;
   if (RegOpenKeyExA(hKey, (versionKeyPath + "\\" + InstallDir).c_str(), 0, KEY_READ, &installDirKey) == ERROR_SUCCESS)
   {
      fillPythonPath(installDirKey, paths, false);
      RegCloseKey(installDirKey);
   }

   HKEY installPathKey = nullptr;
   if (RegOpenKeyExA(hKey, (versionKeyPath + "\\" + InstallPath).c_str(), 0, KEY_READ, &installPathKey) == ERROR_SUCCESS)
   {
      fillPythonPath(installPathKey, paths, false);
      RegCloseKey(installPathKey);
   }
}
