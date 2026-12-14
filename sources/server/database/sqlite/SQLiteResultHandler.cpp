#include "stdafx.h"

#include "SQLiteResultHandler.h"


using namespace database::sqlite;

CSQLiteResultHandler::CSQLiteResultHandler(sqlite3_stmt* statement)
   : _statement(statement)
{
}

// database::common::IResultHandler implementation
int CSQLiteResultHandler::getColumnCount()
{
   return sqlite3_column_count(_statement);
}

std::string CSQLiteResultHandler::getColumnName(const int columnIndex)
{
   return {sqlite3_column_name(_statement, columnIndex)};
}

bool CSQLiteResultHandler::nextStep()
{
   return sqlite3_step(_statement) == SQLITE_ROW;
}

std::string CSQLiteResultHandler::extractValueAsString(const int columnIndex)
{
   const auto str = reinterpret_cast<const char*>(sqlite3_column_text(_statement, columnIndex));
   if (str == nullptr)
      return {};
   return {str};
}

int CSQLiteResultHandler::extractValueAsInt(const int columnIndex)
{
   return sqlite3_column_int(_statement, columnIndex);
}

float CSQLiteResultHandler::extractValueAsFloat(const int columnIndex)
{
   return static_cast<float>(sqlite3_column_double(_statement, columnIndex));
}

double CSQLiteResultHandler::extractValueAsDouble(const int columnIndex)
{
   return sqlite3_column_double(_statement, columnIndex);
}

const unsigned char* CSQLiteResultHandler::extractValueAsBlob(const int columnIndex)
{
   return static_cast<const unsigned char*>(sqlite3_column_blob(_statement, columnIndex));
}

bool CSQLiteResultHandler::extractValueAsBool(const int columnIndex)
{
   return sqlite3_column_int(_statement, columnIndex) == 1;
}

bool CSQLiteResultHandler::isValueNull(const int columnIndex)
{
   return sqlite3_column_type(_statement, columnIndex) == SQLITE_NULL;
}

boost::posix_time::ptime CSQLiteResultHandler::extractValueAsBoostTime(const int columnIndex)
{
   return boost::posix_time::from_iso_string(extractValueAsString(columnIndex));
}

boost::shared_ptr<shared::CDataContainer> CSQLiteResultHandler::extractValueAsDataContainer(const int columnIndex)
{
   return shared::CDataContainer::make(extractValueAsString(columnIndex));
}
