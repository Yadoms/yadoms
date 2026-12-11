#include "stdafx.h"
#include "Log.h"
#include "logInternal/LogStreamEnhanced.h"

namespace shared
{
   std::map<std::thread::id, std::string> CLog::m_threadNames;

   boost::shared_ptr<logInternal::ILogStream> CLog::logStream()
   {
      return boost::make_shared<logInternal::CLogStreamEnhanced>("YadomsLogger");
   }

   void CLog::setThreadName(const std::string & name)
   {
      auto i = m_threadNames.find(std::this_thread::get_id());
      if (i != m_threadNames.end())
         m_threadNames.erase(i);
         
      m_threadNames.insert(std::make_pair(std::this_thread::get_id(), name));
   }

   const std::string & CLog::getCurrentThreadName()
   {
      auto i = m_threadNames.find(std::this_thread::get_id());
      if (i != m_threadNames.end())
         return i->second;
      static const std::string emptyString;
      return emptyString;
   }
} // namespace shared