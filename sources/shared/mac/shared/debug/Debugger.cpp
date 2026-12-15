#include "stdafx.h"
#include "Debugger.h"
#include <sys/types.h>
#include <sys/sysctl.h>
#include <unistd.h>

using namespace shared::debug;

bool CDebugger::isAvailable()
{
   int mib[4] = { CTL_KERN, KERN_PROC, KERN_PROC_PID, getpid() };
   struct kinfo_proc info = {};
   size_t size = sizeof(info);
   if (sysctl(mib, 4, &info, &size, nullptr, 0) == 0)
      return (info.kp_proc.p_flag & P_TRACED) != 0;
   return false;
}
