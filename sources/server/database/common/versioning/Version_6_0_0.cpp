#include "stdafx.h"
#include "Version_6_0_0.h"
#include "database/common/Query.h"
#include "database/common/DatabaseTables.h"
#include <shared/versioning/SemVer.h>
#include "VersionException.h"
#include <shared/Log.h>

using namespace database::common::versioning;

// Modify this version to a greater value, to force update of current version
const shared::versioning::CSemVer CVersion_6_0_0::Version(6, 0, 0);

void CVersion_6_0_0::checkForUpgrade(const boost::shared_ptr<IDatabaseRequester>& requester,
                                     const shared::versioning::CSemVer& currentVersion)
{
   if (currentVersion < Version)
   {
      //bad version, check base class version
      CVersion_5_2_0::checkForUpgrade(requester, currentVersion);

      //do update stuff
      updateFrom5_2_0(requester);
   }
   else
   {
      //good version
   }
}

// ReSharper disable once CppInconsistentNaming
void CVersion_6_0_0::updateFrom5_2_0(const boost::shared_ptr<IDatabaseRequester>& requester)
{
   try
   {
      YADOMS_LOG(information) << "Upgrading database (5.2.0 -> 6.0.0)...";

      // The aims of this update is to switch from Yadoms 2.5 to Yadoms 3.0 (new web API and client) :

      // Create transaction if supported
      if (requester->transactionSupport())
         requester->transactionBegin();

      //TODO Migration des widgets :
      // - Faire un backup de la base actuelle avant tout (copie du fichier)
      // - traiter les configurations des widgets :
      //   - certaines données sont exprimées en string (exemple "checkbox": "false", "deviceId": "65", ...) ==> A remplacer par les types natifs
      // - migrer les acquisitions des keywords de capacité "pluginStateMessage". La valeur (en JSON) contient un messageId et un messageData. Le messageData était un JSON encodé en string, il devient un json pur.
      // - Convertir les devices virtuels attachés au plugin System en keywords. Mettre à jour ce qui est attaché
      //   - Historiques
      //   - Widgets
      //   - Scripts
      // - Prévoir une progressBar d'update (ça peut être long) ?
      // - Générer un rapport d'update

      //TODO mettre à jour CVersionUpgraderFactory::GetUpgrader pour pointer sur cette classe


      updateDatabaseVersion(requester, Version);

      // Commit transaction
      if (requester->transactionSupport())
         requester->transactionCommit();
   }
   catch (std::exception& ex)
   {
      YADOMS_LOG(fatal) << "Failed to upgrade database (5.2.0 -> 6.0.0) : " << ex.what();
      YADOMS_LOG(fatal) << "Rollback transaction";
      if (requester->transactionSupport())
         requester->transactionRollback();
      throw CVersionException("Failed to update database");
   }
}
