#pragma once
#include <shared/plugin/yPluginApi/historization/PluginState.h>

namespace pluginSystem
{
   //-----------------------------------------------------
   ///\brief A plugin instance state handler
   //-----------------------------------------------------
   class IInstanceStateHandler
   {
   public:
      virtual ~IInstanceStateHandler() = default;

      IInstanceStateHandler() = default;
      IInstanceStateHandler(IInstanceStateHandler&&) = delete;
      IInstanceStateHandler(const IInstanceStateHandler&) = delete;
      IInstanceStateHandler& operator=(IInstanceStateHandler&&) = delete;
      IInstanceStateHandler& operator=(const IInstanceStateHandler&) = delete;

      //-----------------------------------------------------
      ///\brief Set the plugin instance state
      ///\param    [in]    state           The new state
      ///\param    [in]    customMessageId The associated message ID (translatable in the locales file of the plugin). Ignored if state != kCustom or kError.
      ///\param    [in]    customMessageData The message data (used as translation parameters). Ignored if state != kCustom or kError.
      //-----------------------------------------------------
      virtual void setState(const shared::plugin::yPluginApi::historization::EPluginState& state,
                            const std::string& customMessageId = std::string(),
                            const std::map<std::string, std::string>& customMessageData = {}) = 0;
   };
}
