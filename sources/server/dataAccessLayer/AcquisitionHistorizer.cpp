#include "stdafx.h"
#include <shared/currentTime/Provider.h>
#include "AcquisitionHistorizer.h"
#include "database/ITransactionalProvider.h"

#include "notification/acquisition/Notification.hpp"
#include "notification/summary/Notification.hpp"
#include "notification/Helpers.hpp"

using namespace dataAccessLayer;

CAcquisitionHistorizer::CAcquisitionHistorizer(const boost::shared_ptr<database::IDataProvider>& dataProvider)
   : _dataProvider(dataProvider)
{
}

void CAcquisitionHistorizer::saveData(int keywordId,
                                      const shared::plugin::yPluginApi::historization::IHistorizable& data)
{
   auto currentDate = shared::currentTime::Provider().now();

   const auto transactionalEngine = _dataProvider->getTransactionalEngine();

   try
   {
      if (transactionalEngine)
         transactionalEngine->transactionBegin();

      const auto savedData = saveData(keywordId, data, currentDate);
      const auto savedSummary = saveDataSummary(keywordId, data, currentDate);

      if (transactionalEngine)
         transactionalEngine->transactionCommit();


      if (savedData)
         notification::CHelpers::postNotification(boost::make_shared<notification::acquisition::CNotification>(savedData));

      if (!savedSummary.empty())
         notification::CHelpers::postNotification(boost::make_shared<notification::summary::CNotification>(savedSummary));
   }
   catch (std::exception&)
   {
      if (transactionalEngine)
         transactionalEngine->transactionRollback();
      throw;
   }
}

void CAcquisitionHistorizer::saveData(std::vector<int> keywordIdVect,
                                      const std::vector<boost::shared_ptr<const shared::plugin::yPluginApi::historization::IHistorizable>>&
                                      dataVect)
{
   auto currentDate = shared::currentTime::Provider().now();

   const auto transactionalEngine = _dataProvider->getTransactionalEngine();

   try
   {
      if (transactionalEngine)
         transactionalEngine->transactionBegin();

      std::vector<boost::shared_ptr<database::entities::CAcquisition>> savedAcquisitions;
      for (unsigned int keywordIdCount = 0; keywordIdCount < keywordIdVect.size(); ++keywordIdCount)
         savedAcquisitions.push_back(saveData(keywordIdVect[keywordIdCount],
                                              *dataVect[keywordIdCount],
                                              currentDate));

      std::vector<boost::shared_ptr<database::entities::CAcquisitionSummary>> savedSummaries;
      for (unsigned int keywordIdCount = 0; keywordIdCount < keywordIdVect.size(); ++keywordIdCount)
      {
         const auto summariesToAdd = saveDataSummary(keywordIdVect[keywordIdCount],
                                                     *dataVect[keywordIdCount],
                                                     currentDate);
         if (!summariesToAdd.empty())
            savedSummaries.insert(savedSummaries.end(),
                                  summariesToAdd.begin(),
                                  summariesToAdd.end());
      }

      if (transactionalEngine)
         transactionalEngine->transactionCommit();

      for (const auto& savedAcquisition : savedAcquisitions)
         notification::CHelpers::postNotification(boost::make_shared<notification::acquisition::CNotification>(savedAcquisition));

      if (!savedSummaries.empty())
         notification::CHelpers::postNotification(boost::make_shared<notification::summary::CNotification>(savedSummaries));
   }
   catch (std::exception&)
   {
      if (transactionalEngine)
         transactionalEngine->transactionRollback();
      throw;
   }
}

boost::shared_ptr<database::entities::CAcquisition> CAcquisitionHistorizer::saveData(
   int keywordId,
   const shared::plugin::yPluginApi::historization::IHistorizable& data,
   boost::posix_time::ptime& dataTime) const
{
   return data.getMeasureType() == shared::plugin::yPluginApi::EMeasureType::kIncrement
             ? _dataProvider->getAcquisitionRequester()->incrementData(keywordId,
                                                                       data.formatValue(),
                                                                       dataTime)
             : _dataProvider->getAcquisitionRequester()->saveData(keywordId,
                                                                  data.formatValue(),
                                                                  dataTime);
}

std::vector<boost::shared_ptr<database::entities::CAcquisitionSummary>> CAcquisitionHistorizer::saveDataSummary(
   int keywordId,
   const shared::plugin::yPluginApi::historization::IHistorizable& data,
   boost::posix_time::ptime& dataTime) const
{
   if (data.getHistoryDepth() == shared::plugin::yPluginApi::EHistoryDepth::kNoHistory)
      return {};

   //only update summary data if already exists
   //if not exists it will be created by SQLiteSummaryDataTask
   std::vector<boost::shared_ptr<database::entities::CAcquisitionSummary>> acquisitionSummary;

   if (_dataProvider->getAcquisitionRequester()->summaryDataExists(keywordId,
                                                                   database::entities::EAcquisitionSummaryType::kHour,
                                                                   dataTime))
      acquisitionSummary.push_back(_dataProvider->getAcquisitionRequester()->saveSummaryData(keywordId,
                                                                                             database::entities::EAcquisitionSummaryType::kHour,
                                                                                             dataTime));
   if (_dataProvider->getAcquisitionRequester()->summaryDataExists(keywordId,
                                                                   database::entities::EAcquisitionSummaryType::kDay,
                                                                   dataTime))
      acquisitionSummary.push_back(_dataProvider->getAcquisitionRequester()->saveSummaryData(keywordId,
                                                                                             database::entities::EAcquisitionSummaryType::kDay,
                                                                                             dataTime));
   if (_dataProvider->getAcquisitionRequester()->summaryDataExists(keywordId,
                                                                   database::entities::EAcquisitionSummaryType::kMonth,
                                                                   dataTime))
      acquisitionSummary.push_back(_dataProvider->getAcquisitionRequester()->saveSummaryData(keywordId,
                                                                                             database::entities::EAcquisitionSummaryType::kMonth,
                                                                                             dataTime));
   if (_dataProvider->getAcquisitionRequester()->summaryDataExists(keywordId,
                                                                   database::entities::EAcquisitionSummaryType::kYear,
                                                                   dataTime))
      acquisitionSummary.push_back(_dataProvider->getAcquisitionRequester()->saveSummaryData(keywordId,
                                                                                             database::entities::EAcquisitionSummaryType::kYear,
                                                                                             dataTime));

   return acquisitionSummary;
}
