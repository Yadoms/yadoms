#pragma once

#include <filesystem>
#include <map>
#include <optional>
#include <string>

//-----------------------------
///\brief Simple INI configuration file loader
//-----------------------------
class CIniFile final
{
public:
   CIniFile() = default;
   ~CIniFile() = default;

   //-----------------------------
   ///\brief Load key/value pairs from an INI file
   ///\param [in] filePath Path to the INI file
   ///\param [in] appDir Directory to use for ${application.dir} and ${application.configDir} expansion
   ///\return true if file was opened and parsed, false if file does not exist or could not be opened
   //-----------------------------
   bool load(const std::filesystem::path& filePath,
             const std::filesystem::path& appDir);

   //-----------------------------
   ///\brief Retrieve a value by key (e.g. "server.port")
   ///\param [in] key Full key name
   ///\return Value if present, std::nullopt otherwise
   //-----------------------------
   std::optional<std::string> get(const std::string& key) const;

private:
   std::map<std::string, std::string> _values;
};
