#pragma once
#include <Poco/Runnable.h>
#include <shared/event/EventHandler.hpp>
#include <shared/versioning/SemVer.h>
#include "IPathProvider.h"
#include "dataAccessLayer/IDataAccessLayer.h"
#include "dateTime/TimeZoneProvider.h"
#include "i18n/ITranslator.h"
#include "web/IWebServer.h"
#include "web/rest/service/IRestService.h"
#include <atomic>
#include <memory>
#include <mutex>

namespace pluginSystem
{
   class CManager;
}


//-----------------------------------------------------------------------------
/// \brief              Yadoms supervisor
//-----------------------------------------------------------------------------
class CSupervisor final : public Poco::Runnable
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

   ~CSupervisor() override = default;

   //-----------------------------------------------------------------------------
   /// \brief		                     The main method (blocking, returns at Yadoms exit)
   //-----------------------------------------------------------------------------
   void run() override;

   //-----------------------------------------------------------------------------
   /// \brief  Ask the supervisor to stop
   //-----------------------------------------------------------------------------
   void requestToStop();

private:
   std::unique_ptr<web::IWebServer> createPocoBasedWebServer(
      const std::string& address,
      unsigned short port,
      bool useSsl,
      unsigned short securedPort,
      bool allowExternalAccess,
      const boost::filesystem::path& webServerPath,
      const boost::shared_ptr<std::vector<boost::shared_ptr<web::rest::service::IRestService>>>& restServices,
      const boost::shared_ptr<dataAccessLayer::IConfigurationManager>& configurationManager,
      bool skipPasswordCheck) const;

   static std::unique_ptr<web::IWebServer> createOatppBasedWebServer(
      const std::string& address,
      unsigned short port,
      bool useHttps,
      unsigned short httpsPort,
      const boost::filesystem::path& webServerPath,
      const boost::filesystem::path& httpsLocalCertificateFile,
      const boost::filesystem::path& httpsPrivateKeyFile,
      const boost::shared_ptr<std::vector<boost::shared_ptr<web::rest::service::IRestService>>>& restServices,
      const boost::shared_ptr<dataAccessLayer::IConfigurationManager>& configurationManager,
      bool skipPasswordCheck,
      std::shared_ptr<i18n::ITranslator> translator);


   //-----------------------------------------------------------------------------
   /// \brief		                     The supervisor event handler
   //-----------------------------------------------------------------------------
   shared::event::CEventHandler m_eventHandler;

   //-----------------------------------------------------------------------------
   /// \brief		                     The Yadoms paths provider
   //-----------------------------------------------------------------------------
   boost::shared_ptr<const IPathProvider> m_pathProvider;

   const shared::versioning::CSemVer m_yadomsVersion;

   std::atomic<bool> m_stopRequested{false};
   mutable std::mutex m_pluginManagerMutex;
   std::weak_ptr<pluginSystem::CManager> m_pluginManager;
};
