#pragma once

#include "sqlite3.h"
#include "database/common/Query.h"
#include "database/IDatabaseRequester.h"
#include "database/DatabaseException.hpp"

namespace database
{
   namespace sqlite
   {
      class CSQLiteRequester final : public IDatabaseRequester
      {
      public:
         explicit CSQLiteRequester(std::string dbFile);
         ~CSQLiteRequester() override = default;

         // IDatabaseEngine implementation
         void initialize() override;
         void finalize() override;
         boost::shared_ptr<shared::CDataContainer> getInformation() override;
         // [END] IDatabaseEngine implementation

         // IDatabaseRequester implementation
         boost::shared_ptr<common::CQuery> newQuery() override;
         void queryEntities(common::adapters::IResultAdapter* adapter, const common::CQuery& querytoExecute) override;
         int queryStatement(const common::CQuery& querytoExecute, bool throwIfFails = true) override;
         int queryCount(const common::CQuery& querytoExecute) override;
         QueryRow querySingleLine(const common::CQuery& querytoExecute) override;
         QueryResults query(const common::CQuery& querytoExecute) override;
         bool checkTableExists(const common::CDatabaseTable& tableName) override;
         bool dropTableIfExists(const common::CDatabaseTable& tableName) override;
         bool createTableIfNotExists(const common::CDatabaseTable& tableName, const std::string& tableScript) override;
         void createIndex(const common::CDatabaseTable& tableName, const std::string& indexScript) override;
         bool addTableColumn(const common::CDatabaseTable& tableName, const std::string& columnDef) override;
         void vacuum() override;
         boost::shared_ptr<ITableCreationScriptProvider> getTableCreationScriptProvider() override;
         bool supportInsertOrUpdateStatement() override;
         // [END] IDatabaseRequester implementation

         // ITransactionalProvider implementation
         bool transactionSupport() override;
         void transactionBegin() override;
         void transactionCommit() override;
         void transactionRollback() override;
         bool transactionIsAlreadyCreated() override;
         // [END] ITransactionalProvider implementation

         // IDataBackup implementation
         bool backupSupported() const override;
         uintmax_t backupNeededSpace() const override;
         void backupData(const std::string& backupFolder, ProgressFunc reporter) const override;
         // [END] IDataBackup implementation

      protected:
         static CDatabaseException::EDatabaseReturnCodes fromSQLiteReturnCode(int rc);

      private:
         //--------------------------------------------------------------
         /// \Brief		Do the backup
         //--------------------------------------------------------------
         int doBackup(const std::string& backupFolder, ProgressFunc reporter) const;

         //--------------------------------------------------------------
         /// \Brief		Inject C functions in sqlite engine
         //--------------------------------------------------------------
         void registerExtendedFunctions() const;

         //--------------------------------------------------------------
         /// \Brief		database handler
         //--------------------------------------------------------------
         sqlite3* m_pDatabaseHandler;

         //--------------------------------------------------------------
         /// \Brief		Database path
         //--------------------------------------------------------------
         const std::string m_dbFile;

         //--------------------------------------------------------------
         /// \Brief		true if a transaction is already begin
         //--------------------------------------------------------------
         bool m_bOneTransactionActive;

         //--------------------------------------------------------------
         /// \Brief		In case of some errors, (database locked,...) the query may be retried
         //--------------------------------------------------------------
         static int m_maxTries;

         //--------------------------------------------------------------
         /// \Brief		Time to wait for a lock owned by another connection to be released
         //--------------------------------------------------------------
         static constexpr int m_busyTimeoutMs = 5000;
      };
   } //namespace sqlite
} //namespace database 
