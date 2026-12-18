#include "stdafx.h"
#include "PluginStateMessage.h"
#include "../StandardCapacity.h"
#include "../StandardUnits.h"


namespace shared::plugin::yPluginApi::historization
{
   DECLARE_CAPACITY(PluginStateMessageCapacity, "pluginStateMessage", CStandardUnits::NoUnit(), EKeywordDataType::kJson);

   CPluginStateMessage::CPluginStateMessage(const std::string& keywordName,
                                            const EKeywordAccessMode& accessMode)
      : CSingleHistorizableData(keywordName,
                                PluginStateMessageCapacity(),
                                accessMode)
   {
   }

   void CPluginStateMessage::setMessage(const std::string& messageId)
   {
      auto dc = CDataContainer::make();
      dc->set("messageId", messageId);
      set(dc);
   }

   void CPluginStateMessage::setMessage(const std::string& messageId,
                                        const std::map<std::string,
                                                       std::string>& messageDataParameters)
   {
      auto dc = CDataContainer::make();
      dc->set("messageId", messageId);
      dc->set("messageData", CDataContainer::make(messageDataParameters));
      set(dc);
   }


   std::string CPluginStateMessage::getMessageId() const
   {
      return get()->getWithDefault("messageId",
                                   std::string());
   }

   std::map<std::string, std::string> CPluginStateMessage::getMessageData() const
   {
      return get()->getAsMap<std::string>("messageData");
   }
}
