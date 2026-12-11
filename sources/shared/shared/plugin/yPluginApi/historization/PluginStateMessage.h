#pragma once
#include "SingleHistorizableData.hpp"
#include <shared/DataContainer.h>

namespace shared::plugin::yPluginApi::historization
{
   //-----------------------------------------------------
   ///\brief The plugin state historizable object
   //-----------------------------------------------------
   class CPluginStateMessage final : public CSingleHistorizableData<boost::shared_ptr<CDataContainer>>
   {
   public:
      //-----------------------------------------------------
      ///\brief                     Constructor
               ///\param[in] keywordName     Yadoms keyword name
               ///\param[in] accessMode      The access mode
      //-----------------------------------------------------
      explicit CPluginStateMessage(const std::string& keywordName,
                                   const EKeywordAccessMode& accessMode = EKeywordAccessMode::kGet);

      CPluginStateMessage(const CPluginStateMessage&) = delete;
      CPluginStateMessage(CPluginStateMessage&&) = delete;
      CPluginStateMessage& operator=(const CPluginStateMessage&) = delete;
      CPluginStateMessage& operator=(CPluginStateMessage&&) = delete;

      ~CPluginStateMessage() override = default;

      //-----------------------------------------------------
      ///\brief                     Set message
               ///\param[in] messageId       The message (can be i18n code)
      //-----------------------------------------------------
      void setMessage(const std::string& messageId);

      //-----------------------------------------------------
      ///\brief                              Set message
               ///\param[in] messageId                The message (can be i18n code)
               ///\param[in] messageDataParameters    The message data parameters (map of <param, value>)
      //-----------------------------------------------------
      void setMessage(const std::string& messageId,
                      const std::map<std::string, std::string>& messageDataParameters);

      //-----------------------------------------------------
      ///\brief                     Get the messageId
               ///\return                    The messageId
      //-----------------------------------------------------
      std::string getMessageId() const;

      //-----------------------------------------------------
      ///\brief                     Get the messageData
               ///\return                    The messageData
      //-----------------------------------------------------
      std::map<std::string, std::string> getMessageData() const;
   };
}
