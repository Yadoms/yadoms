#include "stdafx.h"
#include "RestEndPoint.h"
#include "Update.h"
#include "task/RunningTaskMutex.h"
#include "web/rest/ErrorAnswer.h"
#include "web/rest/Helpers.h"
#include "web/rest/NoContentAnswer.h"
#include "web/rest/SuccessAnswer.h"


using namespace web::rest::service;

CUpdate::CUpdate(boost::shared_ptr<update::IUpdateManager> updateManager,
                 boost::shared_ptr<task::CScheduler> taskScheduler)
   : _updateManager(std::move(updateManager)),
     _taskScheduler(std::move(taskScheduler)),
     _updateYadomsInProgressTaskUidHandler(boost::make_shared<task::CRunningTaskMutex>(_taskScheduler))
{
}

boost::shared_ptr<std::vector<boost::shared_ptr<IRestEndPoint>>> CUpdate::endPoints()
{
   if (_endPoints != nullptr)
      return _endPoints;

   _endPoints = boost::make_shared<std::vector<boost::shared_ptr<IRestEndPoint>>>();

   _endPoints->push_back(MAKE_ENDPOINT(kPost, "updates/forcecheck", forceCheckForUpdatesV2));
   _endPoints->push_back(MAKE_ENDPOINT(kGet, "updates", getAvailableUpdatesV2));

   _endPoints->push_back(MAKE_ENDPOINT(kPost, "updates/yadoms/{version}", updateYadomsV2));

   _endPoints->push_back(MAKE_ENDPOINT(kPost, "updates/plugins/{pluginName}/{version}", updatePluginV2));
   _endPoints->push_back(MAKE_ENDPOINT(kDelete, "updates/plugins/{pluginName}", removePluginV2));

   _endPoints->push_back(MAKE_ENDPOINT(kPost, "updates/widgets/{widgetName}/{version}", updateWidgetV2));
   _endPoints->push_back(MAKE_ENDPOINT(kDelete, "updates/widgets/{widgetName}", removeWidgetV2));

   _endPoints->push_back(MAKE_ENDPOINT(kPost, "updates/scriptInterpreters/{scriptInterpreterName}/{version}", updateScriptInterpreterV2));
   _endPoints->push_back(MAKE_ENDPOINT(kDelete, "updates/scriptInterpreters/{scriptInterpreterName}", removeScriptInterpreterV2));

   return _endPoints;
}

std::string CUpdate::findYadomsPackageUrl(const std::string& version) const
{
   const auto updates = _updateManager->getUpdates(true);

   // Use '|' separator instead of '.' because version contains '.'
   if (updates->exists("yadoms|versions|newest|" + version + "|downloadUrl", '|'))
      return updates->get("yadoms|versions|newest|" + version + "|downloadUrl", '|');
   if (updates->exists("yadoms|versions|newer|" + version + "|downloadUrl", '|'))
      return updates->get("yadoms|versions|newer|" + version + "|downloadUrl", '|');
   if (updates->exists("yadoms|versions|older|" + version + "|downloadUrl", '|'))
      return updates->get("yadoms|versions|older|" + version + "|downloadUrl", '|');
   throw std::invalid_argument("Version not found");
}

std::pair<bool, std::string> CUpdate::findComponentPackageUrl(const std::string& componentTag,
                                                              const std::string& componentName,
                                                              const std::string& version) const
{
   const auto updates = _updateManager->getUpdates(true);

   // Use '|' separator instead of '.' because version contains '.'

   // Updateable component
   if (updates->exists(componentTag + "|updateable|" + componentName + "|versions|newest|" + version + "|downloadUrl", '|'))
      return std::make_pair(false,
                            updates->get(componentTag + "|updateable|" + componentName + "|versions|newest|" + version + "|downloadUrl",
                                         '|'));
   if (updates->exists(componentTag + "|updateable|" + componentName + "|versions|newer|" + version + "|downloadUrl", '|'))
      return std::make_pair(false,
                            updates->get(componentTag + "|updateable|" + componentName + "|versions|newer|" + version + "|downloadUrl",
                                         '|'));
   if (updates->exists(componentTag + "|updateable|" + componentName + "|versions|older|" + version + "|downloadUrl", '|'))
      return std::make_pair(false,
                            updates->get(componentTag + "|updateable|" + componentName + "|versions|older|" + version + "|downloadUrl",
                                         '|'));

   // New component
   if (updates->exists(componentTag + "|new|" + componentName + "|versions|newest|" + version + "|downloadUrl", '|'))
      return std::make_pair(true,
                            updates->get(componentTag + "|new|" + componentName + "|versions|newest|" + version + "|downloadUrl", '|'));
   if (updates->exists(componentTag + "|new|" + componentName + "|versions|versions|" + version + "|downloadUrl", '|'))
      return std::make_pair(true,
                            updates->get(componentTag + "|new|" + componentName + "|versions|versions|" + version + "|downloadUrl",
                                         '|'));
   throw std::invalid_argument("Version not found");
}

void CUpdate::extractVersions(const boost::shared_ptr<shared::CDataContainer>& updates,
                              const std::string& path)
{
   if (!updates->exists(path))
      return;

   const auto versions = updates->getKeys(path);
   updates->remove(path);
   updates->set(path, versions);
}

void CUpdate::extractComponentVersions(const boost::shared_ptr<shared::CDataContainer>& updates,
                                       const std::string& componentTag)
{
   auto nodePath = componentTag + ".updateable";
   if (updates->exists(nodePath))
   {
      for (const auto& component : updates->getKeys(nodePath))
      {
         auto versionPath = nodePath;
         versionPath.append(".").append(component).append(".versions.");
         extractVersions(updates, versionPath + "newest");
         extractVersions(updates, versionPath + "newer");
         extractVersions(updates, versionPath + "older");
      }
   }

   nodePath = componentTag + ".new";
   if (updates->exists(nodePath))
   {
      for (const auto& plugin : updates->getKeys(nodePath))
      {
         auto versionPath = nodePath;
         versionPath.append(".").append(plugin).append(".versions.");
         extractVersions(updates, versionPath + "newest");
         extractVersions(updates, versionPath + "versions");
      }
   }
}

boost::shared_ptr<shared::CDataContainer> CUpdate::formatUpdates(const boost::shared_ptr<shared::CDataContainer>& availableUpdates)
{
   auto updates = availableUpdates->copy();

   extractVersions(updates, "yadoms.versions.newest");
   extractVersions(updates, "yadoms.versions.newer");
   extractVersions(updates, "yadoms.versions.older");

   extractComponentVersions(updates, "plugins");
   extractComponentVersions(updates, "widgets");
   extractComponentVersions(updates, "scriptInterpreters");

   return updates;
}

boost::shared_ptr<web::rest::IAnswer> CUpdate::forceCheckForUpdatesV2(const boost::shared_ptr<IRequest>& request) const
{
   try
   {
      _updateManager->asyncScanForUpdates();

      return boost::make_shared<CNoContentAnswer>();
   }
   catch (const std::exception&)
   {
      return boost::make_shared<CErrorAnswer>(shared::http::ECodes::kInternalServerError,
                                              "Fail to scan for available updates");
   }
}

boost::shared_ptr<web::rest::IAnswer> CUpdate::getAvailableUpdatesV2(const boost::shared_ptr<IRequest>& request) const
{
   try
   {
      const auto includePrereleases = request->queryParamExists("include-prereleases");
      const auto updates = formatUpdates(_updateManager->getUpdates(includePrereleases));

      if (updates->empty())
         return boost::make_shared<CNoContentAnswer>();

      return boost::make_shared<CSuccessAnswer>(*updates);
   }
   catch (const std::exception&)
   {
      return boost::make_shared<CErrorAnswer>(shared::http::ECodes::kInternalServerError,
                                              "Fail to get available updates");
   }
}

boost::shared_ptr<web::rest::IAnswer> CUpdate::updateYadomsV2(const boost::shared_ptr<IRequest>& request) const
{
   try
   {
      const auto version = request->pathVariable("version");

      if (!_updateYadomsInProgressTaskUidHandler->inProgressTaskUid().empty())
         return boost::make_shared<CErrorAnswer>(shared::http::ECodes::kBadRequest,
                                                 "task already in progress");

      const auto taskUid = _updateManager->updateYadomsAsync(findYadomsPackageUrl(version));
      _updateYadomsInProgressTaskUidHandler->setInProgressTaskUid(taskUid);

      YADOMS_LOG(information) << "Task : " << taskUid << " successfully started";

      return CHelpers::createLongRunningOperationAnswer(taskUid);
   }
   catch (const std::exception& exception)
   {
      YADOMS_LOG(error) << "Fail to update Yadoms : " << exception.what();
      return boost::make_shared<CErrorAnswer>(shared::http::ECodes::kInternalServerError,
                                              "Fail to update Yadoms");
   }
}

boost::shared_ptr<web::rest::IAnswer> CUpdate::updateComponentV2(
   const std::string& componentName,
   std::map<std::string, boost::shared_ptr<task::IRunningTaskMutex>>& updateComponentsInProgressTaskUidHandler,
   const std::function<std::string()>& updateTask) const
{
   try
   {
      if (!_updateYadomsInProgressTaskUidHandler->inProgressTaskUid().empty())
         return boost::make_shared<CErrorAnswer>(shared::http::ECodes::kBadRequest,
                                                 "Yadoms update is in progress");

      const auto inProgressTaskHandler = updateComponentsInProgressTaskUidHandler.find(componentName);
      if (inProgressTaskHandler == updateComponentsInProgressTaskUidHandler.end())
         updateComponentsInProgressTaskUidHandler[componentName] = boost::make_shared<task::CRunningTaskMutex>(_taskScheduler);
      else if (!inProgressTaskHandler->second->inProgressTaskUid().empty())
         return boost::make_shared<CErrorAnswer>(shared::http::ECodes::kBadRequest,
                                                 "task already in progress");

      const auto taskUid = updateTask();

      updateComponentsInProgressTaskUidHandler[componentName]->setInProgressTaskUid(taskUid);

      YADOMS_LOG(information) << "Task : " << taskUid << " successfully started";

      return CHelpers::createLongRunningOperationAnswer(taskUid);
   }
   catch (const std::exception& exception)
   {
      YADOMS_LOG(error) << "Fail to update component " << componentName << " : " << exception.what();
      return boost::make_shared<CErrorAnswer>(shared::http::ECodes::kInternalServerError,
                                              "Fail to update component");
   }
}

boost::shared_ptr<web::rest::IAnswer> CUpdate::removeComponentV2(
   const std::string& componentName,
   std::map<std::string, boost::shared_ptr<task::IRunningTaskMutex>>& updateComponentsInProgressTaskUidHandler,
   const std::function<std::string()>& removeTask) const
{
   try
   {
      if (!_updateYadomsInProgressTaskUidHandler->inProgressTaskUid().empty())
         return boost::make_shared<CErrorAnswer>(shared::http::ECodes::kBadRequest,
                                                 "Yadoms update is in progress");

      const auto inProgressTaskHandler = updateComponentsInProgressTaskUidHandler.find(componentName);
      if (inProgressTaskHandler == updateComponentsInProgressTaskUidHandler.end())
         updateComponentsInProgressTaskUidHandler[componentName] = boost::make_shared<task::CRunningTaskMutex>(_taskScheduler);
      else if (!inProgressTaskHandler->second->inProgressTaskUid().empty())
         return boost::make_shared<CErrorAnswer>(shared::http::ECodes::kBadRequest,
                                                 "task already in progress");

      const auto taskUid = removeTask();

      updateComponentsInProgressTaskUidHandler[componentName]->setInProgressTaskUid(taskUid);

      YADOMS_LOG(information) << "Task : " << taskUid << " successfully started";

      return CHelpers::createLongRunningOperationAnswer(taskUid);
   }
   catch (const std::exception& exception)
   {
      YADOMS_LOG(error) << "Fail to remove component : " << componentName << " : " << exception.what();
      return boost::make_shared<CErrorAnswer>(shared::http::ECodes::kInternalServerError,
                                              "Fail to remove component");
   }
}

boost::shared_ptr<web::rest::IAnswer> CUpdate::updatePluginV2(const boost::shared_ptr<IRequest>& request)
{
   try
   {
      const auto pluginName = request->pathVariable("pluginName");
      const auto version = request->pathVariable("version");

      return updateComponentV2("plugin/" + pluginName,
                               _updatePluginsInProgressTaskUidHandler,
                               [&pluginName, &version, this]()
                               {
                                  const auto componentUrl = findComponentPackageUrl("plugins",
                                                                                    pluginName,
                                                                                    version);

                                  return componentUrl.first
                                            ? _updateManager->installPluginAsync(componentUrl.second)
                                            : _updateManager->updatePluginAsync(pluginName,
                                                                                componentUrl.second);
                               });
   }
   catch (const std::exception& exception)
   {
      YADOMS_LOG(error) << "Fail to update plugin : " << exception.what();
      return boost::make_shared<CErrorAnswer>(shared::http::ECodes::kInternalServerError,
                                              "Fail to update plugin");
   }
}

boost::shared_ptr<web::rest::IAnswer> CUpdate::removePluginV2(const boost::shared_ptr<IRequest>& request)
{
   try
   {
      const auto pluginName = request->pathVariable("pluginName");

      return removeComponentV2(pluginName,
                               _updatePluginsInProgressTaskUidHandler,
                               [&pluginName, this]()
                               {
                                  return _updateManager->removePluginAsync(pluginName);
                               });
   }
   catch (const std::exception& exception)
   {
      YADOMS_LOG(error) << "Fail to remove plugin : " << exception.what();
      return boost::make_shared<CErrorAnswer>(shared::http::ECodes::kInternalServerError,
                                              "Fail to remove plugin");
   }
}

boost::shared_ptr<web::rest::IAnswer> CUpdate::updateWidgetV2(const boost::shared_ptr<IRequest>& request)
{
   try
   {
      const auto widgetName = request->pathVariable("widgetName");
      const auto version = request->pathVariable("version");

      return updateComponentV2("widget/" + widgetName,
                               _updateWidgetsInProgressTaskUidHandler,
                               [&widgetName, &version, this]()
                               {
                                  const auto componentUrl = findComponentPackageUrl("widgets",
                                                                                    widgetName,
                                                                                    version);

                                  return componentUrl.first
                                            ? _updateManager->installWidgetAsync(componentUrl.second)
                                            : _updateManager->updateWidgetAsync(widgetName,
                                                                                componentUrl.second);
                               });
   }
   catch (const std::exception& exception)
   {
      YADOMS_LOG(error) << "Fail to update widget : " << exception.what();
      return boost::make_shared<CErrorAnswer>(shared::http::ECodes::kInternalServerError,
                                              "Fail to update widget");
   }
}

boost::shared_ptr<web::rest::IAnswer> CUpdate::removeWidgetV2(const boost::shared_ptr<IRequest>& request)
{
   try
   {
      const auto widgetName = request->pathVariable("widgetName");

      return removeComponentV2(widgetName,
                               _updateWidgetsInProgressTaskUidHandler,
                               [&widgetName, this]()
                               {
                                  return _updateManager->removeWidgetAsync(widgetName);
                               });
   }
   catch (const std::exception& exception)
   {
      YADOMS_LOG(error) << "Fail to remove widget : " << exception.what();
      return boost::make_shared<CErrorAnswer>(shared::http::ECodes::kInternalServerError,
                                              "Fail to remove widget");
   }
}

boost::shared_ptr<web::rest::IAnswer> CUpdate::updateScriptInterpreterV2(const boost::shared_ptr<IRequest>& request)
{
   try
   {
      const auto scriptInterpreterName = request->pathVariable("scriptInterpreterName");
      const auto version = request->pathVariable("version");

      return updateComponentV2("scriptInterpreter/" + scriptInterpreterName,
                               _updateScriptInterpretersInProgressTaskUidHandler,
                               [&scriptInterpreterName, &version, this]()
                               {
                                  const auto componentUrl = findComponentPackageUrl("scriptInterpreters",
                                                                                    scriptInterpreterName,
                                                                                    version);

                                  return componentUrl.first
                                            ? _updateManager->installScriptInterpreterAsync(componentUrl.second)
                                            : _updateManager->updateScriptInterpreterAsync(scriptInterpreterName,
                                                                                           componentUrl.second);
                               });
   }
   catch (const std::exception& exception)
   {
      YADOMS_LOG(error) << "Fail to update script interpreter : " << exception.what();
      return boost::make_shared<CErrorAnswer>(shared::http::ECodes::kInternalServerError,
                                              "Fail to update script interpreter");
   }
}

boost::shared_ptr<web::rest::IAnswer> CUpdate::removeScriptInterpreterV2(const boost::shared_ptr<IRequest>& request)
{
   try
   {
      const auto scriptInterpreterName = request->pathVariable("scriptInterpreterName");

      return removeComponentV2(scriptInterpreterName,
                               _updateScriptInterpretersInProgressTaskUidHandler,
                               [&scriptInterpreterName, this]()
                               {
                                  return _updateManager->removeScriptInterpreterAsync(scriptInterpreterName);
                               });
   }
   catch (const std::exception& exception)
   {
      YADOMS_LOG(error) << "Fail to remove script interpreter : " << exception.what();
      return boost::make_shared<CErrorAnswer>(shared::http::ECodes::kInternalServerError,
                                              "Fail to remove script interpreter");
   }
}
