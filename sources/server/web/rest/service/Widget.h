#pragma once

#include "IRestService.h"
#include "database/IDataProvider.h"

namespace web::rest::service
{
   class CWidget final : public IRestService
   {
   public:
      explicit CWidget(const boost::shared_ptr<database::IDataProvider>& dataProvider,
                       std::string webServerPath);

      CWidget(const CWidget&) = delete;
      CWidget(CWidget&&) = delete;
      CWidget& operator=(const CWidget&) = delete;
      CWidget& operator=(CWidget&&) = delete;
      ~CWidget() override = default;

      // IRestService implementation
      boost::shared_ptr<std::vector<boost::shared_ptr<IRestEndPoint>>> endPoints() override;
      // [END] IRestService implementation

   private:
      boost::shared_ptr<IAnswer> getWidgetsV2(const boost::shared_ptr<IRequest>& request) const;
      boost::shared_ptr<IAnswer> createWidgetV2(const boost::shared_ptr<IRequest>& request) const;
      boost::shared_ptr<IAnswer> updateWidgetV2(const boost::shared_ptr<IRequest>& request) const;
      boost::shared_ptr<IAnswer> deleteWidgetV2(const boost::shared_ptr<IRequest>& request) const;

      boost::shared_ptr<database::IDataProvider> _dataProvider;
      boost::shared_ptr<std::vector<boost::shared_ptr<IRestEndPoint>>> _endPoints;
   };
}
