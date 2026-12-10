#pragma once
#include <functional>
#include <string>
#include <boost/filesystem/path.hpp>

namespace task::exportData
{
   class IExportDataHandler
   {
   public:
      virtual ~IExportDataHandler() = default;

      virtual std::string taskName() const = 0;
      virtual std::string i18nLabel() const = 0;
      virtual int maxTries() = 0;
      virtual bool checkEnoughSpace(const boost::filesystem::path& tempFolder) = 0;
      virtual void collectDataTo(const boost::filesystem::path& tempFolder,
                                 std::function<void(int)> onProgressionPercentFct) = 0;
   };
}
