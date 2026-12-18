#include "stdafx.h"
#include "IniFile.h"
#include <fstream>

namespace
{
   std::string trim(const std::string& s)
   {
      const auto first = s.find_first_not_of(" \t\r\n");
      if (first == std::string::npos)
         return {};
      const auto last = s.find_last_not_of(" \t\r\n");
      return s.substr(first, last - first + 1);
   }

   std::string replaceAll(std::string str,
                          const std::string& from,
                          const std::string& to)
   {
      std::size_t pos = 0;
      while ((pos = str.find(from, pos)) != std::string::npos)
      {
         str.replace(pos, from.length(), to);
         pos += to.length();
      }
      return str;
   }
} // namespace

bool CIniFile::load(const std::filesystem::path& filePath,
                    const std::filesystem::path& appDir)
{
   std::ifstream file(filePath);
   if (!file.is_open())
      return false;

   const auto configDirStr = filePath.has_parent_path()
                                ? filePath.parent_path().string()
                                : appDir.string();
   const auto appDirStr = appDir.string();

   std::string currentSection;
   std::string line;
   bool firstLine = true;

   while (std::getline(file, line))
   {
      if (firstLine)
      {
         firstLine = false;
         // Strip UTF-8 BOM if present
         if (line.size() >= 3 &&
             static_cast<unsigned char>(line[0]) == 0xEF &&
             static_cast<unsigned char>(line[1]) == 0xBB &&
             static_cast<unsigned char>(line[2]) == 0xBF)
         {
            line.erase(0, 3);
         }
      }

      const auto trimmed = trim(line);
      if (trimmed.empty() || trimmed[0] == ';' || trimmed[0] == '#')
         continue;

      if (trimmed.front() == '[' && trimmed.back() == ']')
      {
         currentSection = trim(trimmed.substr(1, trimmed.size() - 2));
         continue;
      }

      const auto eqPos = trimmed.find('=');
      if (eqPos == std::string::npos)
         continue;

      const auto key = trim(trimmed.substr(0, eqPos));
      if (key.empty())
         continue;

      auto value = trim(trimmed.substr(eqPos + 1));
      value = replaceAll(std::move(value), "${application.configDir}", configDirStr);
      value = replaceAll(std::move(value), "${application.dir}", appDirStr);

      const auto fullKey = currentSection.empty()
                              ? key
                              : (currentSection + "." + key);
      _values[fullKey] = std::move(value);
   }

   return true;
}

std::optional<std::string> CIniFile::get(const std::string& key) const
{
   const auto it = _values.find(key);
   if (it != _values.end())
      return it->second;
   return std::nullopt;
}
