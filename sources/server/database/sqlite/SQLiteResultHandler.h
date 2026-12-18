#pragma once

#include "sqlite3.h"
#include "database/common/IResultHandler.h"

namespace database::sqlite
{
   class CSQLiteResultHandler final : public common::IResultHandler
   {
   public:
      explicit CSQLiteResultHandler(sqlite3_stmt* statement);

      CSQLiteResultHandler(const CSQLiteResultHandler&) = delete;
      CSQLiteResultHandler(CSQLiteResultHandler&&) = delete;
      CSQLiteResultHandler& operator=(const CSQLiteResultHandler&) = delete;
      CSQLiteResultHandler& operator=(CSQLiteResultHandler&&) = delete;

      ~CSQLiteResultHandler() override = default;

      // database::common::IResultHandler implementation
      int getColumnCount() override;
      std::string getColumnName(int columnIndex) override;
      bool nextStep() override;
      std::string extractValueAsString(int columnIndex) override;
      int extractValueAsInt(int columnIndex) override;
      float extractValueAsFloat(int columnIndex) override;
      double extractValueAsDouble(int columnIndex) override;
      const unsigned char* extractValueAsBlob(int columnIndex) override;
      bool extractValueAsBool(int columnIndex) override;
      bool isValueNull(int columnIndex) override;
      boost::posix_time::ptime extractValueAsBoostTime(int columnIndex) override;
      boost::shared_ptr<shared::CDataContainer> extractValueAsDataContainer(int columnIndex) override;
      // [END] - database::common::IResultHandler implementation

   private:
      sqlite3_stmt* _statement;
   };
}
