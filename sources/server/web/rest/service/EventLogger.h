#pragma once
#include "IRestService.h"
#include "dataAccessLayer/IEventLogger.h"

namespace web::rest::service
{
   class CEventLogger final : public IRestService
   {
   public:
      explicit CEventLogger(const boost::shared_ptr<dataAccessLayer::IEventLogger>& dataProvider);

      CEventLogger(const CEventLogger&) = delete;
      CEventLogger(CEventLogger&&) = delete;
      CEventLogger& operator=(const CEventLogger&) = delete;
      CEventLogger& operator=(CEventLogger&&) = delete;

      ~CEventLogger() override = default;

      // IRestService implementation
      boost::shared_ptr<std::vector<boost::shared_ptr<IRestEndPoint>>> endPoints() override;
      // [END] IRestService implementation

   private:
      boost::shared_ptr<dataAccessLayer::IEventLogger> _dataProvider;
      boost::shared_ptr<std::vector<boost::shared_ptr<IRestEndPoint>>> _endPoints;
   };
}
