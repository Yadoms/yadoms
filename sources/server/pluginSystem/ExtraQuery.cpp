#include "stdafx.h"
#include "ExtraQuery.h"

#include <utility>
#include "i18n/Labels.h"

using namespace pluginSystem;

CExtraQuery::CExtraQuery(boost::shared_ptr<shared::plugin::yPluginApi::IExtraQueryData> data,
                         std::string pluginType)
   : _data(std::move(data)),
     _pluginType(std::move(pluginType))
{
}

enum
{
   kFinished = shared::event::kUserFirstId,
   kError
};

boost::shared_ptr<shared::plugin::yPluginApi::IExtraQueryData> CExtraQuery::getData() const
{
   return _data;
}

void CExtraQuery::sendSuccess(const boost::shared_ptr<shared::CDataContainer>& data)
{
   _eventHandler.postEvent(kFinished,
                           data);
}

void CExtraQuery::sendError(const std::string& errorMessage)
{
   _eventHandler.postEvent(kError,
                           errorMessage);
}

void CExtraQuery::registerCallback(task::ITask::TaskProgressFunc callback)
{
   _progressNotifier = std::move(callback);
}

void CExtraQuery::waitForExtraQueryProcess()
{
   while (true)
   {
      switch (_eventHandler.waitForEvents())
      {
      case kFinished:
         _progressNotifier(true,
                           100,
                           i18n::CLabels::ExtraQuerySuccess,
                           "",
                           _eventHandler.getEventData<boost::shared_ptr<shared::CDataContainer>>());
         return;
      case kError:
         _progressNotifier(false,
                           100,
                           i18n::CLabels::ExtraQueryFail,
                           _eventHandler.getEventData<std::string>(),
                           shared::CDataContainer::make());
         return;
      default:
         break;
      }
   }
}

void CExtraQuery::reportProgress(float progression,
                                 const std::string& message)
{
   //use callback directly (if using _eventHandler, there are bad side effects)
   _progressNotifier(true,
                     progression,
                     (message.find(':') == std::string::npos
                         ? "plugin." + _pluginType + ":"
                         : "")
                     + message,
                     "",
                     shared::CDataContainer::make());
}
