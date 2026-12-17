#pragma once
#include <shared/event/EventHandler.hpp>
#include <shared/versioning/SemVer.h>
#include "IPathProvider.h"
#include <atomic>
#include <memory>
#include <mutex>
#include <thread>

#include "pluginSystem/Manager.h"


//-----------------------------------------------------------------------------
/// \brief              Yadoms supervisor
//-----------------------------------------------------------------------------
class CSupervisor final
{
   //--------------------------------------------------------------
   /// \brief	Event IDs
   //--------------------------------------------------------------
   enum
   {
      kStopRequested = shared::event::kUserFirstId,
      // Yadoms stop was required
   };

public:
   //-----------------------------------------------------------------------------
   /// \brief		                        Constructor
   /// \param[in] pathProvider            The Yadoms paths provider
   /// \param[in] yadomsVersion           The Yadoms version
   //-----------------------------------------------------------------------------
   CSupervisor(boost::shared_ptr<const IPathProvider> pathProvider,
               const shared::versioning::CSemVer& yadomsVersion);

   CSupervisor(const CSupervisor&) = delete;
   CSupervisor(CSupervisor&&) = delete;
   CSupervisor& operator=(const CSupervisor&) = delete;
   CSupervisor& operator=(CSupervisor&&) = delete;

   ~CSupervisor();

   //-----------------------------------------------------------------------------
   /// \brief  Ask the supervisor to stop
   //-----------------------------------------------------------------------------
   void requestToStop();

private:
   //-----------------------------------------------------------------------------
   /// \brief		                     The main method (blocking, returns at Yadoms exit)
   //-----------------------------------------------------------------------------
   void run();

   shared::event::CEventHandler _eventHandler;

   boost::shared_ptr<const IPathProvider> _pathProvider;

   const shared::versioning::CSemVer _yadomsVersion;

   std::atomic<bool> _stopRequested{false};
   mutable std::mutex _pluginManagerMutex;
   std::weak_ptr<pluginSystem::CManager> _pluginManager;

   std::thread _thread;
};
