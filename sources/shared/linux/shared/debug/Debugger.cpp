#include "stdafx.h"
#include "Debugger.h"
#include <fstream>
#include <string>

using namespace shared::debug;

bool CDebugger::isAvailable()
{
   std::ifstream statusFile("/proc/self/status");
   if (!statusFile.is_open())
      return false;

   std::string line;
   const std::string prefix("TracerPid:");
   while (std::getline(statusFile, line))
   {
      if (line.compare(0, prefix.size(), prefix) == 0)
      {
         try
         {
            const auto tracerPid = std::stoi(line.substr(prefix.size()));
            return tracerPid != 0;
         }
         catch (...)
         {
            return false;
         }
      }
   }
   return false;
}
