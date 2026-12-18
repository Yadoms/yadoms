#pragma once

#include "IRestService.h"
#include "database/IDataProvider.h"
#include "pluginSystem/Manager.h"


namespace web::rest::service
{
   class CRecipient final : public IRestService
   {
   public:
      explicit CRecipient(boost::shared_ptr<database::IDataProvider> dataProvider,
                          std::shared_ptr<pluginSystem::CManager> pluginManager);

      CRecipient(const CRecipient&) = delete;
      CRecipient(CRecipient&&) = delete;
      CRecipient& operator=(const CRecipient&) = delete;
      CRecipient& operator=(CRecipient&&) = delete;

      ~CRecipient() override = default;

      // IRestService implementation
      boost::shared_ptr<std::vector<boost::shared_ptr<IRestEndPoint>>> endPoints() override;
      // [END] IRestService implementation

   private:
      boost::shared_ptr<IAnswer> getRecipientsV2(const boost::shared_ptr<IRequest>& request) const;
      boost::shared_ptr<IAnswer> createRecipientV2(const boost::shared_ptr<IRequest>& request) const;
      boost::shared_ptr<IAnswer> updateRecipientV2(const boost::shared_ptr<IRequest>& request) const;
      boost::shared_ptr<IAnswer> deleteRecipientV2(const boost::shared_ptr<IRequest>& request) const;
      std::unique_ptr<shared::CDataContainer> getAvailableFields() const;
      std::pair<std::string, std::string> fromFieldName(const std::string& fieldName) const;
      boost::shared_ptr<IAnswer> getFieldsV2(const boost::shared_ptr<IRequest>& request) const;

      boost::shared_ptr<database::IDataProvider> _dataProvider;
      std::shared_ptr<pluginSystem::CManager> _pluginManager;
      boost::shared_ptr<std::vector<boost::shared_ptr<IRestEndPoint>>> _endPoints;
   };
}
