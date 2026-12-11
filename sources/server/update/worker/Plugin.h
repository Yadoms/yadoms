#pragma once
#include "WorkerHelpers.h"
#include "pluginSystem/Manager.h"

namespace update::worker
{
   class CPlugin
   {
   public:
      //---------------------------------------------
      ///\brief                        Install a new plugin
      //---------------------------------------------
      static void install(const CWorkerHelpers::WorkerProgressFunc& progressCallback,
                          const std::string& downloadUrl,
                          const std::shared_ptr<pluginSystem::CManager>& pluginManager,
                          const boost::filesystem::path& pluginsPath);

      //---------------------------------------------
      ///\brief                        Update a plugin
      //---------------------------------------------
      static void update(const CWorkerHelpers::WorkerProgressFunc& progressCallback,
                         const std::string& pluginName,
                         const std::string& downloadUrl,
                         const std::shared_ptr<pluginSystem::CManager>& pluginManager,
                         const boost::filesystem::path& pluginsPath);

      //---------------------------------------------
      ///\brief                        Remove a plugin
      //---------------------------------------------
      static void remove(const CWorkerHelpers::WorkerProgressFunc& progressCallback,
                         const std::string& pluginName,
                         const std::shared_ptr<pluginSystem::CManager>& pluginManager,
                         const boost::filesystem::path& pluginsPath);
   };
}
