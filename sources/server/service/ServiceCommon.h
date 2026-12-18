#pragma once

#include <functional>
#include <string>
#include <vector>

namespace service
{
   using NotifyReadyCallback = std::function<void()>;
   using RunCallback = std::function<int(bool isRunningAsService, const NotifyReadyCallback& notifyReady)>;

   //-----------------------------
   ///\brief Normalize legacy "--option:value" syntax to "--option=value" for service options
   ///\param [in] args Input UTF-8 arguments
   ///\return Normalized arguments
   //-----------------------------
   std::vector<std::string> normalizeServiceArguments(const std::vector<std::string>& args);
} // namespace service
