#include "stdafx.h"
#include "ExtraQuery.h"

#include <utility>
#include "ExtraQueryData.h"

using namespace plugin_cpp_api;

CExtraQuery::CExtraQuery(const plugin_IPC::toPlugin::ExtraQuery& msg,
                         boost::function1<void, const boost::shared_ptr<shared::CDataContainer>&> sucessCallback,
                         boost::function1<void, const std::string&> errorCallback,
                         boost::function2<void, float, const std::string&> progressionCallback)
   : _data(boost::make_shared<CExtraQueryData>(msg.query(),
                                               shared::CDataContainer::make(msg.data()),
                                               msg.device())),
     _sucessCallback(std::move(sucessCallback)),
     _errorCallback(std::move(errorCallback)),
     _progressionCallback(std::move(progressionCallback))
{
}

boost::shared_ptr<shared::plugin::yPluginApi::IExtraQueryData> CExtraQuery::getData() const
{
   return _data;
}

void CExtraQuery::sendSuccess(const boost::shared_ptr<shared::CDataContainer>& result)
{
   _sucessCallback(result);
}

void CExtraQuery::sendError(const std::string& errorMessage)
{
   _errorCallback(errorMessage);
}

void CExtraQuery::reportProgress(float progression,
                                 const std::string& message)
{
   _progressionCallback(progression, message);
}
