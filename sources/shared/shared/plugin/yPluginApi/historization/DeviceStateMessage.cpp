#include "stdafx.h"
#include "DeviceStateMessage.h"
#include "../StandardCapacity.h"
#include "../StandardUnits.h"


namespace shared::plugin::yPluginApi::historization
{
   DECLARE_CAPACITY(DeviceStateMessageCapacity, "deviceStateMessage", CStandardUnits::NoUnit(), EKeywordDataType::kJson);

   CDeviceStateMessage::CDeviceStateMessage(const std::string& keywordName,
                                            const EKeywordAccessMode& accessMode,
                                            const EHistoryDepth& historyDepth)
      : CSingleHistorizableData(keywordName,
                                DeviceStateMessageCapacity(),
                                accessMode,
                                shared::CDataContainer::make(),
                                EMeasureType::kAbsolute,
                                typeInfo::CEmptyTypeInfo::Empty,
                                historyDepth)
   {
   }

   void CDeviceStateMessage::setMessage(const std::string& messageId)
   {
      auto dc = CDataContainer::make();
      dc->set("messageId", messageId);
      set(dc);
   }

   void CDeviceStateMessage::setMessage(const std::string& messageId,
                                        const std::map<std::string,
                                                       std::string>& messageDataParameters)
   {
      auto dc = CDataContainer::make();
      dc->set("messageId", messageId);
      dc->set("messageData", CDataContainer::make(messageDataParameters));
      set(dc);
   }


   std::string CDeviceStateMessage::getMessageId() const
   {
      return get()->getWithDefault("messageId",
                                   std::string());
   }

   std::map<std::string, std::string> CDeviceStateMessage::getMessageData() const
   {
      return get()->getAsMap<std::string>("messageData");
   }
}
