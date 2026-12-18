#pragma once
#include "IRestService.h"
#include "database/IDataProvider.h"
#include "communication/ISendMessageAsync.h"
#include "dataAccessLayer/IKeywordManager.h"

namespace web::rest::service
{
   class CKeyword final : public IRestService
   {
   public:
      explicit CKeyword(boost::shared_ptr<database::IDataProvider> dataProvider,
                        boost::shared_ptr<dataAccessLayer::IKeywordManager> keywordManager,
                        communication::ISendMessageAsync& messageSender);

      CKeyword(const CKeyword&) = delete;
      CKeyword(CKeyword&&) = delete;
      CKeyword& operator=(const CKeyword&) = delete;
      CKeyword& operator=(CKeyword&&) = delete;

      ~CKeyword() override = default;

      // IRestService implementation
      boost::shared_ptr<std::vector<boost::shared_ptr<IRestEndPoint>>> endPoints() override;
      // [END] IRestService implementation

   private:
      boost::shared_ptr<IAnswer> getKeywordsV2(const boost::shared_ptr<IRequest>& request) const;
      boost::shared_ptr<IAnswer> getKeywordsAcquisitionsV2(const boost::shared_ptr<IRequest>& request) const;
      boost::shared_ptr<IAnswer> updateKeywordV2(const boost::shared_ptr<IRequest>& request) const;
      boost::shared_ptr<IAnswer> sendCommandV2(const boost::shared_ptr<IRequest>& request) const;

      //-----------------------------------------
      ///\brief   Data provider
      //-----------------------------------------
      boost::shared_ptr<database::IDataProvider> _dataProvider;

      //-----------------------------------------
      ///\brief   Keyword manager
      //-----------------------------------------
      boost::shared_ptr<dataAccessLayer::IKeywordManager> _keywordManager;
      boost::shared_ptr<std::vector<boost::shared_ptr<IRestEndPoint>>> _endPoints;

      //-----------------------------------------
      ///\brief   The rest keyword which identifies this rule
      //-----------------------------------------
      static std::string _restKeyword;

      //-----------------------------------------
      ///\brief   The send message interface
      //-----------------------------------------
      communication::ISendMessageAsync& _messageSender;
   };
}
