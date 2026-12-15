#pragma once
#include <functional>
#include <string>
#include <filesystem>

namespace task::exportData
{
   class IExportDataHandler
   {
   public:
      virtual ~IExportDataHandler() = default;

      virtual std::string taskName() const = 0;
      virtual std::string i18nLabel() const = 0;
      virtual int maxTries() = 0;
      virtual bool checkEnoughSpace(const std::filesystem::path& tempFolder) = 0;
      virtual void collectDataTo(const std::filesystem::path& tempFolder,
                                 std::function<void(int)> onProgressionPercentFct) = 0;
   };
}
