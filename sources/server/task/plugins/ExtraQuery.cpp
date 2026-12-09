#include "stdafx.h"
#include <shared/exception/InvalidParameter.hpp>
#include "task/ITask.h"
#include "ExtraQuery.h"
#include "pluginSystem/ExtraQuery.h"

using namespace task::plugins;

CExtraQuery::CExtraQuery(const boost::shared_ptr<pluginSystem::IInstance>& pluginInstance,
                         const boost::shared_ptr<shared::plugin::yPluginApi::IExtraQuery>& query)
   : _pluginInstance(pluginInstance),
     _query(query)
{
   if (!_pluginInstance)
      throw shared::exception::CInvalidParameter("pluginInstance");

   std::string mainKeyword = ":extraQueries.";
   if (!query->getData()->device().empty())
      mainKeyword = ":deviceExtraQueries.";

   _taskName = "plugins." + _pluginInstance->aboutPlugin()->getType() + mainKeyword + query->getData()->query() + ".name";
   _relatedComponent = "plugins." + std::to_string(_pluginInstance->about()->Id());
}

std::string CExtraQuery::getName() const
{
   return _taskName;
}

std::string CExtraQuery::relatedComponent() const
{
   return _relatedComponent;
}

void CExtraQuery::onSetTaskId(const std::string& taskId)
{
   _taskId = taskId;
}

void CExtraQuery::doWork(TaskProgressFunc pFunctor)
{
   const auto queryReal = boost::dynamic_pointer_cast<pluginSystem::CExtraQuery>(_query);
   queryReal->registerCallback(pFunctor);

   _pluginInstance->postExtraQuery(_query, _taskId);

   queryReal->waitForExtraQueryProcess();
}

bool CExtraQuery::isCancellable() const
{
   return false;
}
