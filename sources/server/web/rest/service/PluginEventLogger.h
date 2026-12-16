#pragma once

#include "IRestService.h"
#include "database/IDataProvider.h"

namespace web::rest::service
{
   class CPluginEventLogger final : public IRestService
   {
   public:
      explicit CPluginEventLogger(boost::shared_ptr<database::IDataProvider> dataProvider);

      CPluginEventLogger(const CPluginEventLogger&) = delete;
      CPluginEventLogger(CPluginEventLogger&&) = delete;
      CPluginEventLogger& operator=(const CPluginEventLogger&) = delete;
      CPluginEventLogger& operator=(CPluginEventLogger&&) = delete;

      ~CPluginEventLogger() override = default;

      // IRestService implementation
      boost::shared_ptr<std::vector<boost::shared_ptr<IRestEndPoint>>> endPoints() override;
      // [END] IRestService implementation

   private:
      boost::shared_ptr<database::IDataProvider> _dataProvider;
      boost::shared_ptr<std::vector<boost::shared_ptr<IRestEndPoint>>> _endPoints;
   };
}
