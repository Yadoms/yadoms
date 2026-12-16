#pragma once
#include "IRestService.h"
#include "dataAccessLayer/IConfigurationManager.h"
#include "database/IDataProvider.h"
#include "web/rest/IAnswer.h"

namespace web::rest::service
{
   class CConfiguration final : public IRestService
   {
   public:
      CConfiguration(boost::shared_ptr<database::IDataProvider> m_dataProvider,
                     boost::shared_ptr<dataAccessLayer::IConfigurationManager> configurationManager);

      CConfiguration(const CConfiguration&) = delete;
      CConfiguration(CConfiguration&&) = delete;
      CConfiguration& operator=(const CConfiguration&) = delete;
      CConfiguration& operator=(CConfiguration&&) = delete;

      ~CConfiguration() override = default;

      // IRestService implementation
      boost::shared_ptr<std::vector<boost::shared_ptr<IRestEndPoint>>> endPoints() override;
      // [END] IRestService implementation

   private:
      // REST Api v2
      boost::shared_ptr<IAnswer> getServerConfigurationV2(const boost::shared_ptr<IRequest>& request) const;
      boost::shared_ptr<IAnswer> updateServerConfigurationV2(const boost::shared_ptr<IRequest>& request) const;
      boost::shared_ptr<IAnswer> resetServerConfigurationV2(const boost::shared_ptr<IRequest>& request) const;
      boost::shared_ptr<IAnswer> getExternalConfigurationV2(const boost::shared_ptr<IRequest>& request) const;
      boost::shared_ptr<IAnswer> saveExternalConfigurationV2(const boost::shared_ptr<IRequest>& request) const;

      boost::shared_ptr<database::IDataProvider> _dataProvider;
      boost::shared_ptr<dataAccessLayer::IConfigurationManager> _configurationManager;
      static std::string _restKeyword;

      boost::shared_ptr<std::vector<boost::shared_ptr<IRestEndPoint>>> _endPoints;
   };
}
