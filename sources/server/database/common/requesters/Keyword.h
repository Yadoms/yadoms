#pragma once
#include "database/IDataProvider.h"
#include "database/IDatabaseRequester.h"
#include "database/IKeywordRequester.h"

namespace database::common::requesters
{
   //--------------------------------------------------------------
   /// \Brief		   Keyword requester for SQLite database
   //--------------------------------------------------------------
   class CKeyword final : public IKeywordRequester
   {
   public:
      //--------------------------------------------------------------
      /// \Brief		   Constructor
            /// \param [in]	databaseRequester    The database requester
      //--------------------------------------------------------------
      explicit CKeyword(boost::shared_ptr<IDatabaseRequester> databaseRequester);

      CKeyword(const CKeyword&) = delete;
      CKeyword(CKeyword&&) = delete;
      CKeyword& operator=(const CKeyword&) = delete;
      CKeyword& operator=(CKeyword&&) = delete;

      ~CKeyword() override = default;

      // IKeywordRequester implementation
      void addKeyword(const entities::CKeyword& newKeyword) override;
      std::vector<boost::shared_ptr<entities::CKeyword>> getKeywordsMatchingCapacity(const std::string& capacity) const override;
      std::vector<boost::shared_ptr<entities::CKeyword>> getKeywordsMatchingCriteria(
         const std::vector<shared::plugin::yPluginApi::EKeywordDataType>& expectedKeywordTypes,
         const std::vector<std::string>& expectedCapacities,
         const std::vector<shared::plugin::yPluginApi::EKeywordAccessMode>& expectedKeywordAccesses,
         const std::vector<shared::plugin::yPluginApi::EHistoryDepth>& expectedKeywordHistoryDepth,
         bool blacklisted) const override;
      std::vector<boost::shared_ptr<entities::CKeyword>> getKeywords(
         const std::set<int>& keywordIds,
         const boost::optional<int>& deviceId,
         const boost::optional<std::string>& friendlyName,
         const std::set<std::string>& capacityName,
         const std::set<shared::plugin::yPluginApi::EKeywordDataType>& dataType,
         const std::set<std::string>& units,
         const boost::optional<shared::plugin::yPluginApi::EKeywordAccessMode>& accessMode,
         const boost::optional<shared::plugin::yPluginApi::EMeasureType>& measure,
         const boost::optional<shared::plugin::yPluginApi::EHistoryDepth>& historyDepth,
         bool blacklistedIncluded = false,
         bool pluginStateKeywordsIncluded = false) override;
      boost::shared_ptr<entities::CKeyword> getKeyword(int deviceId,
                                                       const std::string& keyword) const override;
      boost::shared_ptr<entities::CKeyword> getKeyword(int keywordId) const override;
      std::vector<boost::shared_ptr<entities::CKeyword>> getKeywordIdFromFriendlyName(int deviceId,
                                                                                      const std::string& friendlyName) const override;
      std::vector<boost::shared_ptr<entities::CKeyword>> getKeywords(int deviceId) const override;
      std::vector<boost::shared_ptr<entities::CKeyword>> getAllKeywords() const override;
      std::vector<boost::shared_ptr<entities::CKeyword>> getDeviceKeywordsWithCapacity(
         int deviceId,
         const std::string& capacityName,
         const shared::plugin::yPluginApi::EKeywordAccessMode& accessMode) const override;
      boost::shared_ptr<entities::CAcquisition> getKeywordLastAcquisition(int keywordId,
                                                                          bool throwIfNotExists = true) override;
      std::string getKeywordLastData(int keywordId,
                                     bool throwIfNotExists = true) override;
      std::vector<boost::tuple<int, std::string>> getKeywordListLastData(const std::vector<int>& keywordIds) override;
      void updateKeywordBlacklistState(int keywordId,
                                       bool blacklist) override;
      void removeKeyword(int keywordId) override;
      void updateKeywordFriendlyName(int keywordId,
                                     const std::string& newFriendlyName) override;
      void updateLastValue(int keywordId,
                           const boost::posix_time::ptime& valueDatetime,
                           const std::string& value) override;
      void updateKeywordName(int keywordId,
                             const std::string& newName) override;
      void updateKeyword(const entities::CKeyword& keyword) const override;
      // [END] IKeywordRequester implementation

   private:
      //--------------------------------------------------------------
      /// \Brief		   The database requester
      //--------------------------------------------------------------
      boost::shared_ptr<IDatabaseRequester> _databaseRequester;
   };
}
