#include "stdafx.h"
#include "Recipient.h"
#include <utility>

#include "web/poco/RestDispatcherHelpers.hpp"
#include "web/poco/RestResult.h"

namespace web::rest::service
{
   CRecipient::CRecipient(boost::shared_ptr<database::IDataProvider> dataProvider,
                          std::shared_ptr<pluginSystem::CManager> pluginManager)
      : _dataProvider(std::move(dataProvider)),
        _pluginManager(std::move(pluginManager))
   {
   }

   const std::string& CRecipient::getRestKeyword()
   {
      return RestKeyword;
   }

   void CRecipient::configurePocoDispatcher(poco::CRestDispatcher& dispatcher)
   {
      REGISTER_DISPATCHER_HANDLER(dispatcher, "GET", (RestKeyword), CRecipient::getAllRecipientsV1)
      REGISTER_DISPATCHER_HANDLER(dispatcher, "GET", (RestKeyword)("*"), CRecipient::getOneRecipientV1)
      REGISTER_DISPATCHER_HANDLER_WITH_INDIRECTOR(dispatcher, "DELETE", (RestKeyword), CRecipient::removeAllRecipientsV1,
                                                  CRecipient::transactionalMethodV1)
      REGISTER_DISPATCHER_HANDLER_WITH_INDIRECTOR(dispatcher, "DELETE", (RestKeyword)("*"), CRecipient::removeOneRecipientV1,
                                                  CRecipient::transactionalMethodV1)
      REGISTER_DISPATCHER_HANDLER_WITH_INDIRECTOR(dispatcher, "POST", (RestKeyword), CRecipient::addRecipientV1,
                                                  CRecipient::transactionalMethodV1)
      REGISTER_DISPATCHER_HANDLER_WITH_INDIRECTOR(dispatcher, "PUT", (RestKeyword)("*"), CRecipient::updateRecipientV1,
                                                  CRecipient::transactionalMethodV1)

      REGISTER_DISPATCHER_HANDLER(dispatcher, "GET", (RestKeyword)(RestFieldKeyword), CRecipient::getAllRecipientFieldsV1)
      REGISTER_DISPATCHER_HANDLER(dispatcher, "GET", (RestKeyword)(RestFieldKeyword)("*"), CRecipient::getAllRecipientsByFieldV1)
   }


   boost::shared_ptr<shared::serialization::IDataSerializable> CRecipient::transactionalMethodV1(
      poco::CRestDispatcher::CRestMethodHandler realMethod,
      const std::vector<std::string>& parameters, const std::string& requestContent)
   {
      boost::shared_ptr<database::ITransactionalProvider> pTransactionalEngine = _dataProvider->getTransactionalEngine();
      boost::shared_ptr<shared::serialization::IDataSerializable> result;
      try
      {
         if (pTransactionalEngine)
            pTransactionalEngine->transactionBegin();
         result = realMethod(parameters, requestContent);
      }
      catch (std::exception& ex)
      {
         result = poco::CRestResult::GenerateError(ex);
      }
      catch (...)
      {
         result = poco::CRestResult::GenerateError("unknown exception recipient rest method");
      }

      if (pTransactionalEngine)
      {
         if (poco::CRestResult::isSuccess(*boost::dynamic_pointer_cast<shared::CDataContainer>(result)))
            pTransactionalEngine->transactionCommit();
         else
            pTransactionalEngine->transactionRollback();
      }
      return result;
   }

   boost::shared_ptr<shared::serialization::IDataSerializable> CRecipient::getOneRecipientV1(
      const std::vector<std::string>& parameters, const std::string& requestContent)
   {
      if (parameters.size() <= 1)
         return poco::CRestResult::GenerateError("Invalid parameter count (need id of the recipient in url)");

      int recipientId = boost::lexical_cast<int>(parameters[1]);
      boost::shared_ptr<database::entities::CRecipient> recipient = _dataProvider->getRecipientRequester()->getRecipient(recipientId);
      return poco::CRestResult::GenerateSuccess(recipient);
   }

   boost::shared_ptr<shared::serialization::IDataSerializable> CRecipient::getAllRecipientsByFieldV1(
      const std::vector<std::string>& parameters, const std::string& requestContent)
   {
      if (parameters.size() != 3)
         return poco::CRestResult::GenerateError("Invalid parameter count (need name of the field in url)");

      std::string fieldName = parameters[2];
      std::vector<boost::shared_ptr<database::entities::CRecipientField>> fields = _dataProvider->getRecipientRequester()->
                                                                                                   getFieldsByName(fieldName);
      shared::CDataContainer collection;
      collection.set(RestFieldKeyword, fields);
      return poco::CRestResult::GenerateSuccess(collection);
   }

   boost::shared_ptr<shared::serialization::IDataSerializable> CRecipient::getAllRecipientsV1(
      const std::vector<std::string>& parameters, const std::string& requestContent)
   {
      std::vector<boost::shared_ptr<database::entities::CRecipient>> dvList = _dataProvider->getRecipientRequester()->getRecipients();
      shared::CDataContainer collection;
      collection.set(getRestKeyword(), dvList);
      return poco::CRestResult::GenerateSuccess(collection);
   }

   boost::shared_ptr<shared::serialization::IDataSerializable> CRecipient::getAllRecipientFieldsV1(
      const std::vector<std::string>& parameters, const std::string& requestContent)
   {
      std::vector<boost::shared_ptr<database::entities::CRecipientField>> dvList = _dataProvider->getRecipientRequester()->getFields();
      shared::CDataContainer collection;
      collection.set(RestFieldKeyword, dvList);
      return poco::CRestResult::GenerateSuccess(collection);
   }

   boost::shared_ptr<shared::serialization::IDataSerializable> CRecipient::addRecipientV1(
      const std::vector<std::string>& parameters, const std::string& requestContent)
   {
      try
      {
         database::entities::CRecipient toAdd;
         toAdd.fillFromSerializedString(requestContent);
         boost::shared_ptr<database::entities::CRecipient> recipientFound = _dataProvider->getRecipientRequester()->addRecipient(toAdd);
         return poco::CRestResult::GenerateSuccess(recipientFound);
      }
      catch (std::exception& ex)
      {
         return poco::CRestResult::GenerateError(ex);
      }
      catch (...)
      {
         return poco::CRestResult::GenerateError("unknown exception in creating a new recipient");
      }
   }

   boost::shared_ptr<shared::serialization::IDataSerializable> CRecipient::updateRecipientV1(
      const std::vector<std::string>& parameters, const std::string& requestContent)
   {
      if (parameters.size() <= 1)
         return poco::CRestResult::GenerateError("Invalid parameter count (need id of the recipient to update in url)");

      int recipientId = boost::lexical_cast<int>(parameters[1]);
      try
      {
         database::entities::CRecipient toUpdate;
         toUpdate.fillFromSerializedString(requestContent);
         if (!toUpdate.Id.isDefined() || toUpdate.Id() != recipientId)
            return poco::CRestResult::GenerateError("The recipient id in url does not match request content recipient id");

         boost::shared_ptr<database::entities::CRecipient> recipientFound = _dataProvider->getRecipientRequester()->updateRecipient(toUpdate);
         return poco::CRestResult::GenerateSuccess(recipientFound);
      }
      catch (std::exception& ex)
      {
         return poco::CRestResult::GenerateError(ex);
      }
      catch (...)
      {
         return poco::CRestResult::GenerateError("unknown exception in creating a new recipient");
      }
   }

   boost::shared_ptr<shared::serialization::IDataSerializable> CRecipient::removeOneRecipientV1(
      const std::vector<std::string>& parameters, const std::string& requestContent)
   {
      try
      {
         if (parameters.size() > 1)
         {
            int recipientId = boost::lexical_cast<int>(parameters[1].c_str());
            _dataProvider->getRecipientRequester()->removeRecipient(recipientId);
            return poco::CRestResult::GenerateSuccess();
         }
         return poco::CRestResult::GenerateError("The recipient to delete must have an id");
      }
      catch (std::exception& ex)
      {
         return poco::CRestResult::GenerateError(ex);
      }
      catch (...)
      {
         return poco::CRestResult::GenerateError("unknown exception in deleting a recipient");
      }
   }

   boost::shared_ptr<shared::serialization::IDataSerializable> CRecipient::removeAllRecipientsV1(
      const std::vector<std::string>& parameters, const std::string& requestContent)
   {
      try
      {
         _dataProvider->getRecipientRequester()->removeAllRecipients();
         return poco::CRestResult::GenerateSuccess();
      }
      catch (std::exception& ex)
      {
         return poco::CRestResult::GenerateError(ex);
      }
      catch (...)
      {
         return poco::CRestResult::GenerateError("unknown exception in deleting a recipient");
      }
   }
}
