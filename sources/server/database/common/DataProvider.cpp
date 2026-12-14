#include "stdafx.h"
#include "DataProvider.h"
#include "versioning/VersionUpgraderFactory.h"
#include "versioning/VersionException.h"
#include "DatabaseTables.h"
#include "adapters/SingleValueAdapter.hpp"
#include "SummaryDataTask.h"
#include "PurgeTask.h"
#include <boost/asio/post.hpp>
#include <shared/Log.h>
#include "database/DatabaseException.hpp"

using namespace database::common;

CDataProvider::CDataProvider(const boost::shared_ptr<IDatabaseRequester>& databaseRequester)
   : _databaseRequester(databaseRequester)
{
}

CDataProvider::~CDataProvider()
{
   CDataProvider::stopMaintenanceTasks();
   CDataProvider::unload();
}

shared::versioning::CSemVer CDataProvider::getVersion() const
{
   try
   {
      if (!_databaseRequester->checkTableExists(CConfigurationTable::getTableName())
         && !_databaseRequester->checkTableExists(CDatabaseTable("Configuration")))
      {
         // New database
         return {};
      }

      // Configuration table changed from Database 4.2.0 version (updated to 4.2.0 in Yadoms 2.1.0 version).
      // As database version is stored in the Configuration table and this table structure changed,
      // we have to know the current table structure before get Database version
      // To check table structure, just check if "Database" record exists (if yes, database is from old version)
      auto newDatabaseQuery = _databaseRequester->newQuery();
      newDatabaseQuery->SelectCount().
                        From(CConfigurationTable::getTableName()).
                        Where(CConfigurationTable::getSectionColumnName(), CQUERY_OP_EQUAL, "Database");
      const auto isOldDatabase = _databaseRequester->queryCount(*newDatabaseQuery) == 1;

      if (isOldDatabase)
      {
         auto qVersion = _databaseRequester->newQuery();
         qVersion->Select(CDatabaseColumn("value")).
                   From(CDatabaseTable("Configuration")).
                   Where(CDatabaseColumn("section"), CQUERY_OP_EQUAL, "Database").
                   And(CDatabaseColumn("name"), CQUERY_OP_EQUAL, "Version");

         adapters::CSingleValueAdapter<std::string> adapter;
         _databaseRequester->queryEntities(&adapter, *qVersion);

         if (auto results = adapter.getResults();
            !results.empty())
            return shared::versioning::CSemVer(results[0]);
      }
      else
      {
         auto qVersion = _databaseRequester->newQuery();
         qVersion->Select(CConfigurationTable::getValueColumnName()).
                   From(CConfigurationTable::getTableName()).
                   Where(CConfigurationTable::getSectionColumnName(), CQUERY_OP_EQUAL, "databaseVersion");

         adapters::CSingleValueAdapter<std::string> adapter;
         _databaseRequester->queryEntities(&adapter, *qVersion);

         if (auto results = adapter.getResults();
            !results.empty())
            return shared::versioning::CSemVer(results[0]);
      }
   }
   catch (std::exception& ex)
   {
      YADOMS_LOG(debug) << "Fail to get version of database : " << ex.what();
   }
   catch (...)
   {
      YADOMS_LOG(debug) << "Fail to get version of database : Unknown exception";
   }

   return {};
}

// IDatabaseProvider implementation
bool CDataProvider::load()
{
   YADOMS_LOG(information) << "Load database";

   bool result;
   try
   {
      //initialize database engine
      _databaseRequester->initialize();

      //check for update
      YADOMS_LOG(information) << "Check for database update...";

      versioning::CVersionUpgraderFactory::GetUpgrader()->checkForUpgrade(_databaseRequester, getVersion());

      //create entities requester (high level queries)
      loadRequesters();

      YADOMS_LOG(information) << "Load database with success";
      result = true;

      //database loaded, start maintenance task
      initializeMaintenanceTasks();
   }
   catch (versioning::CVersionException& exc)
   {
      YADOMS_LOG(error) << "Fail to load database (upgrade error) :\n" << exc.what();
      result = false;
   }
   catch (CDatabaseException& dbException)
   {
      YADOMS_LOG(error) << "Database exception while loading database\n" << dbException.what();
      result = false;
   }
   catch (std::exception& ex)
   {
      YADOMS_LOG(error) << "Exception while loading database\n" << ex.what();
      result = false;
   }
   catch (...)
   {
      YADOMS_LOG(error) << "Unknown exception while loading database\n";
      result = false;
   }
   return result;
}

void CDataProvider::initializeMaintenanceTasks()
{
   _maintenanceIoContext.restart();
   _summaryTimer = std::make_unique<boost::asio::steady_timer>(_maintenanceIoContext);
   _purgeTimer = std::make_unique<boost::asio::steady_timer>(_maintenanceIoContext);
   initializeSummaryComputingTask();
   initializePurgeTask();
   _maintenanceThread = std::thread([this]()
   {
      _maintenanceIoContext.run();
   });
}

void CDataProvider::initializeSummaryComputingTask()
{
   //create the summary computing task
   _maintenanceSummaryComputingTask = boost::make_shared<CSummaryDataTask>(getAcquisitionRequester(), getKeywordRequester());

   //schedule task now (at app start)
   boost::asio::post(_maintenanceIoContext, [this]()
   {
      if (_maintenanceSummaryComputingTask)
         _maintenanceSummaryComputingTask->run();
   });

   //then schedule it to be run each hour (+1 minute in order to give a small latency for plugins): 00h01, 01h01, 02h01, 03h01, 04h01....
   const auto now = boost::posix_time::microsec_clock::universal_time();
   auto firstOccurrence = boost::posix_time::ptime(now.date(), boost::posix_time::hours(now.time_of_day().hours()) + boost::posix_time::minutes(1));
   const auto oneHourOffset = boost::posix_time::hours(1);
   firstOccurrence += oneHourOffset;
   const auto timeToWaitBeforeFirstOccurrence = firstOccurrence - now;

   YADOMS_LOG(information) << "Summary task will happens @" << firstOccurrence.time_of_day().hours() << ":" << firstOccurrence.time_of_day().
      minutes();
   YADOMS_LOG(information) << "Next step in " << timeToWaitBeforeFirstOccurrence.total_seconds() / 60 << " minutes";

   //schedule the timer to launch task each hour +1min
   const auto msWait = static_cast<long>(timeToWaitBeforeFirstOccurrence.total_milliseconds());
   scheduleNextSummaryTask(std::chrono::steady_clock::now() + std::chrono::milliseconds(msWait));
}

void CDataProvider::scheduleNextSummaryTask(std::chrono::steady_clock::time_point nextRun)
{
   _summaryTimer->expires_at(nextRun);
   _summaryTimer->async_wait([this, nextRun](const boost::system::error_code& ec)
   {
      if (ec)
         return;
      if (_maintenanceSummaryComputingTask)
         _maintenanceSummaryComputingTask->run();
      scheduleNextSummaryTask(nextRun + std::chrono::hours(1));
   });
}

void CDataProvider::initializePurgeTask()
{
   //create the purge task
   _maintenancePurgeTask = boost::make_shared<CPurgeTask>(getAcquisitionRequester(), _databaseRequester);

   //schedule task now (at app start)
   boost::asio::post(_maintenanceIoContext, [this]()
   {
      if (_maintenancePurgeTask)
         _maintenancePurgeTask->run();
   });

   const auto now = boost::posix_time::microsec_clock::universal_time();
   auto firstPurgeOccurrence = boost::posix_time::ptime(
      now.date(), boost::posix_time::hours(now.time_of_day().hours()) + boost::posix_time::minutes(15));
   const auto oneDayOffset = boost::posix_time::hours(24);
   firstPurgeOccurrence += oneDayOffset;
   const auto timeToWaitBeforeFirstPurgeOccurrence = firstPurgeOccurrence - now;

   const auto msWait = static_cast<long>(timeToWaitBeforeFirstPurgeOccurrence.total_milliseconds());
   scheduleNextPurgeTask(std::chrono::steady_clock::now() + std::chrono::milliseconds(msWait));
}

void CDataProvider::scheduleNextPurgeTask(std::chrono::steady_clock::time_point nextRun)
{
   _purgeTimer->expires_at(nextRun);
   _purgeTimer->async_wait([this, nextRun](const boost::system::error_code& ec)
   {
      if (ec)
         return;
      if (_maintenancePurgeTask)
         _maintenancePurgeTask->run();
      scheduleNextPurgeTask(nextRun + std::chrono::hours(24));
   });
}


void CDataProvider::unload()
{
   //initialize database engine
   if (_databaseRequester)
      _databaseRequester->finalize();
}

void CDataProvider::stopMaintenanceTasks()
{
   //cancel all tasks
   if (_summaryTimer)
      _summaryTimer->cancel();
   if (_purgeTimer)
      _purgeTimer->cancel();
   _maintenanceIoContext.stop();
   if (_maintenanceThread.joinable())
      _maintenanceThread.join();

   _summaryTimer.reset();
   _purgeTimer.reset();
   _maintenancePurgeTask.reset();
   _maintenanceSummaryComputingTask.reset();
}

void CDataProvider::loadRequesters()
{
   _pluginRequester = boost::make_shared<requesters::CPlugin>(_databaseRequester);
   _configurationRequester = boost::make_shared<requesters::CConfiguration>(_databaseRequester);
   _deviceRequester = boost::make_shared<requesters::CDevice>(_databaseRequester);
   _keywordRequester = boost::make_shared<requesters::CKeyword>(_databaseRequester);
   _pageRequester = boost::make_shared<requesters::CPage>(_databaseRequester);
   _widgetRequester = boost::make_shared<requesters::CWidget>(_databaseRequester);
   _pluginEventLoggerRequester = boost::make_shared<requesters::CPluginEventLogger>(_databaseRequester);
   _eventLoggerRequester = boost::make_shared<requesters::CEventLogger>(_databaseRequester);
   _acquisitionRequester = boost::make_shared<requesters::CAcquisition>(_databaseRequester, _keywordRequester);
   _ruleRequester = boost::make_shared<requesters::CRule>(_databaseRequester);
   _recipientRequester = boost::make_shared<requesters::CRecipient>(_databaseRequester);
}


boost::shared_ptr<database::ITransactionalProvider> CDataProvider::getTransactionalEngine()
{
   if (_databaseRequester->transactionSupport() && !_databaseRequester->transactionIsAlreadyCreated())
      return _databaseRequester;
   return {};
}
