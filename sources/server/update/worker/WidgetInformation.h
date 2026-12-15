#pragma once
#include "IWidgetInformation.h"

namespace update
{
   namespace worker
   {
      class CWidgetInformation : public IWidgetInformation
      {
      public:
         explicit CWidgetInformation(const std::filesystem::path& path);
         virtual ~CWidgetInformation();

         // IWidgetInformation Implementation
         const std::string& getType() const override;
         const shared::versioning::CSemVer& getVersion() const override;
         const std::filesystem::path& getPath() const override;
         // [END] IWidgetInformation Implementation

      private:
         const std::filesystem::path m_path;
         std::string m_type;
         shared::versioning::CSemVer m_version;
      };
   } // namespace worker
} // namespace update
