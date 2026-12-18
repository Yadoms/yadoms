#include "stdafx.h"
#include "ConsoleControlHandler.h"
#include <windows.h> 

namespace shared
{
   namespace process
   {
      boost::function<bool()> CConsoleControlHandler::m_onStopRequestedFct;

      void CConsoleControlHandler::setOnStopRequestedHandler(boost::function<bool()> onStopRequestedFct)
      {
         m_onStopRequestedFct = onStopRequestedFct;
         if (m_onStopRequestedFct.empty())
         {
            // Child processes (plugins, interpreters) are controlled via IPC by Yadoms.
            // Detach from the parent console so closing the Yadoms console window (CTRL_CLOSE_EVENT)
            // doesn't abruptly terminate them with 0xC000013A before clean IPC shutdown.
            ::FreeConsole();
            SetConsoleCtrlHandler(NULL, TRUE);
         }
         else
         {
            SetConsoleCtrlHandler(reinterpret_cast<PHANDLER_ROUTINE>(ctrlHandler), TRUE);
         }
      }

      BOOL CConsoleControlHandler::ctrlHandler(DWORD fdwCtrlType)
      {
         switch (fdwCtrlType)
         {
            // Handle the CTRL-C signal. 
         case CTRL_C_EVENT:
            // CTRL-CLOSE : close console event
         case CTRL_CLOSE_EVENT:
            {
               // Signal stop request and wait for application fully stops
               return m_onStopRequestedFct() ? TRUE : FALSE;
            }
            // Pass other signals to the next handler. 
         case CTRL_BREAK_EVENT:
            return FALSE;

         case CTRL_LOGOFF_EVENT:
            return FALSE;

         case CTRL_SHUTDOWN_EVENT:
            return FALSE;

         default:
            return FALSE;
         }
      }
   }
} // namespace shared::process


