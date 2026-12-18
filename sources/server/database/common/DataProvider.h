#pragma once
#include "database/IDataProvider.h"
#include "database/IDatabaseRequester.h"
#include "requesters/Plugin.h"
#include "requesters/Configuration.h"
#include "requesters/Device.h"
#include "requesters/Keyword.h"
#include "requesters/Page.h"
#include "requesters/Rule.h"
#include "requesters/Widget.h"
#include "requesters/PluginEventLogger.h"
#include "requesters/EventLogger.h"
#include "requesters/Acquisition.h"
#include "requesters/Recipient.h"
#include <boost/asio/io_context.hpp>
#include <boost/asio/steady_timer.hpp>
#include <chrono>
#include <memory>
#include <thread>
#include <shared/versioning/SemVer.h>

#include "PurgeTask.h"
#include "SummaryDataTask.h"


namespace database::common
{
   //--------------------------------------------------------------
   /// \Brief		   Database provider
   //--------------------------------------------------------------
   class CDataProvider final : public IDataProvider
   {
   public:
      //--------------------------------------------------------------
      /// \Brief		   Constructor
         /// \param [in]	databaseRequester: The database engine
      //--------------------------------------------------------------
      explicit CDataProvider(const boost::shared_ptr<IDatabaseRequester>& databaseRequester);

      CDataProvider(const CDataProvider&) = delete;
      CDataProvider(CDataProvider&&) = delete;
      CDataProvider& operator=(const CDataProvider&) = delete;
      CDataProvider& operator=(CDataProvider&&) = delete;

      ~CDataProvider() override;

      // IDatabaseProvider implementation
      bool load() override;
      void unload() override;
      void stopMaintenanceTasks() override;
      boost::shared_ptr<ITransactionalProvider> getTransactionalEngine() override;

      boost::shared_ptr<IPluginRequester> getPluginRequester() override
      {
         return _pluginRequester;
      }

      boost::shared_ptr<IConfigurationRequester> getConfigurationRequester() override
      {
         return _configurationRequester;
      }

      boost::shared_ptr<IDeviceRequester> getDeviceRequester() override
      {
         return _deviceRequester;
      }

      boost::shared_ptr<IKeywordRequester> getKeywordRequester() override
      {
         return _keywordRequester;
      }

      boost::shared_ptr<IPageRequester> getPageRequester() override
      {
         return _pageRequester;
      }

      boost::shared_ptr<IWidgetRequester> getWidgetRequester() override
      {
         return _widgetRequester;
      }

      boost::shared_ptr<IPluginEventLoggerRequester> getPluginEventLoggerRequester() override
      {
         return _pluginEventLoggerRequester;
      }

      boost::shared_ptr<IEventLoggerRequester> getEventLoggerRequester() override
      {
         return _eventLoggerRequester;
      }

      boost::shared_ptr<IAcquisitionRequester> getAcquisitionRequester() override
      {
         return _acquisitionRequester;
      }

      boost::shared_ptr<IRuleRequester> getRuleRequester() override
      {
         return _ruleRequester;
      }

      boost::shared_ptr<IRecipientRequester> getRecipientRequester() override
      {
         return _recipientRequester;
      }

      boost::shared_ptr<IDatabaseRequester> getDatabaseRequester() override
      {
         return _databaseRequester;
      }

      // [END] IDatabaseProvider implementation

      shared::versioning::CSemVer getVersion() const;

   private:
      //--------------------------------------------------------------
      /// \Brief		Load all requesters
      //--------------------------------------------------------------
      void loadRequesters();

      //--------------------------------------------------------------
      /// \Brief		Initialize the maintenance tasks
      //--------------------------------------------------------------
      void initializeMaintenanceTasks();

      //--------------------------------------------------------------
      /// \Brief		Initialize the summary computing task
      //--------------------------------------------------------------
      void initializeSummaryComputingTask();

      //--------------------------------------------------------------
      /// \Brief		Initialize the purge task
      //--------------------------------------------------------------
      void initializePurgeTask();

      void scheduleNextSummaryTask(std::chrono::steady_clock::time_point nextRun);
      void scheduleNextPurgeTask(std::chrono::steady_clock::time_point nextRun);


      boost::shared_ptr<requesters::CPlugin> _pluginRequester;
      boost::shared_ptr<requesters::CConfiguration> _configurationRequester;
      boost::shared_ptr<requesters::CDevice> _deviceRequester;
      boost::shared_ptr<requesters::CKeyword> _keywordRequester;
      boost::shared_ptr<requesters::CPage> _pageRequester;
      boost::shared_ptr<requesters::CWidget> _widgetRequester;
      boost::shared_ptr<requesters::CPluginEventLogger> _pluginEventLoggerRequester;
      boost::shared_ptr<requesters::CEventLogger> _eventLoggerRequester;
      boost::shared_ptr<requesters::CAcquisition> _acquisitionRequester;
      boost::shared_ptr<requesters::CRule> _ruleRequester;
      boost::shared_ptr<requesters::CRecipient> _recipientRequester;
      boost::shared_ptr<IDatabaseRequester> _databaseRequester;

      //--------------------------------------------------------------
      /// \Brief		The maintenance timer io_context and timers
      //--------------------------------------------------------------
      boost::asio::io_context _maintenanceIoContext;
      std::unique_ptr<boost::asio::steady_timer> _summaryTimer;
      std::unique_ptr<boost::asio::steady_timer> _purgeTimer;
      std::thread _maintenanceThread;

      //--------------------------------------------------------------
      /// \Brief		The maintenance summary computing task
      //--------------------------------------------------------------
      boost::shared_ptr<CSummaryDataTask> _maintenanceSummaryComputingTask;

      //--------------------------------------------------------------
      /// \Brief		The maintenance purge task
      //--------------------------------------------------------------
      boost::shared_ptr<CPurgeTask> _maintenancePurgeTask;
   };
}
