#include "stdafx.h"
#include "ServiceCommon.h"

namespace service
{
   namespace
   {
      bool startsWith(const std::string& str,
                      const std::string& prefix)
      {
         return str.rfind(prefix, 0) == 0;
      }
   } // namespace

   std::vector<std::string> normalizeServiceArguments(const std::vector<std::string>& args)
   {
      static const std::vector<std::string> ColonPrefixes = {
         "--pidfile:",
         "--umask:",
         "--displayName:",
         "--description:",
         "--startup:"
      };

      std::vector<std::string> normalized;
      normalized.reserve(args.size());
      for (const auto& arg : args)
      {
         bool replaced = false;
         for (const auto& prefix : ColonPrefixes)
         {
            if (startsWith(arg, prefix))
            {
               std::string converted = arg;
               converted[prefix.size() - 1] = '=';
               normalized.push_back(std::move(converted));
               replaced = true;
               break;
            }
         }
         if (!replaced)
            normalized.push_back(arg);
      }
      return normalized;
   }
} // namespace service
