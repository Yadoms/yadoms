#pragma once

namespace shared::debug
{
   //--------------------------------------------------------------
   /// \brief	This class is used to manage platform-specific debugger functions
   //--------------------------------------------------------------
   class CDebugger
   {
   public:
      //--------------------------------------------------------------
      /// \brief	Check if a debugger is attached to the current process
         /// \return	true if a debugger is attached, false otherwise
      //--------------------------------------------------------------
      static bool isAvailable();
   };
}
