#include "stdafx.h"
#include "Debugger.h"
#include <windows.h>

using namespace shared::debug;

bool CDebugger::isAvailable()
{
   return IsDebuggerPresent() != FALSE;
}
