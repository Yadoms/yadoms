#include "stdafx.h"
#include "ServiceControlHandler.h"
#include <windows.h>
#include <shared/Log.h>

using namespace shared::process;

boost::function<bool()> CServiceControlHandler::_onStopRequestedFct;

void CServiceControlHandler::setOnStopRequestedHandler(const boost::function<bool()>& onStopRequestedFct)
{
   _onStopRequestedFct = onStopRequestedFct;

   _serviceStatusHandle = RegisterServiceCtrlHandlerW(L"", reinterpret_cast<LPHANDLER_FUNCTION>(ServiceControlHandler));
}

SERVICE_STATUS CServiceControlHandler::_serviceStatus;
SERVICE_STATUS_HANDLE CServiceControlHandler::_serviceStatusHandle;

void CServiceControlHandler::ServiceControlHandler(DWORD control)
{
   switch (control)
   {
   case SERVICE_CONTROL_STOP:
   case SERVICE_CONTROL_SHUTDOWN:
      {
         // Signal stop request and wait for application fully stops
         if (!_onStopRequestedFct())
            YADOMS_LOG(error) << "CServiceControlHandler : Fail to wait the app end event";

         _serviceStatus.dwCurrentState = SERVICE_STOP_PENDING;
      }
      break;
   case SERVICE_CONTROL_INTERROGATE:
   default:
      break;
   }
   SetServiceStatus(_serviceStatusHandle, &_serviceStatus);
}
