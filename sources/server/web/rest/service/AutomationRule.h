#pragma once

#include "IRestService.h"
#include "database/IDataProvider.h"
#include "../../../automation/IRuleManager.h"

namespace web::rest::service
{
   class CAutomationRule final : public IRestService
   {
   public:
      CAutomationRule(boost::shared_ptr<database::IDataProvider> dataProvider,
                      boost::shared_ptr<automation::IRuleManager> rulesManager);

      CAutomationRule(const CAutomationRule&) = delete;
      CAutomationRule(CAutomationRule&&) = delete;
      CAutomationRule& operator=(const CAutomationRule&) = delete;
      CAutomationRule& operator=(CAutomationRule&&) = delete;

      ~CAutomationRule() override = default;

      // IRestService implementation
      boost::shared_ptr<std::vector<boost::shared_ptr<IRestEndPoint>>> endPoints() override;
      // [END] IRestService implementation

   private:
      boost::shared_ptr<IAnswer> getInterpretersV2(const boost::shared_ptr<IRequest>& request) const;
      boost::shared_ptr<IAnswer> getCodeTemplateV2(const boost::shared_ptr<IRequest>& request) const;
      boost::shared_ptr<IAnswer> getInterpreterIcon(const boost::shared_ptr<IRequest>& request) const;
      boost::shared_ptr<IAnswer> getRulesV2(const boost::shared_ptr<IRequest>& request) const;
      boost::shared_ptr<IAnswer> getRuleLogV2(const boost::shared_ptr<IRequest>& request) const;
      boost::shared_ptr<IAnswer> createRuleV2(const boost::shared_ptr<IRequest>& request) const;
      boost::shared_ptr<IAnswer> updateRuleV2(const boost::shared_ptr<IRequest>& request) const;
      boost::shared_ptr<IAnswer> deleteRuleV2(const boost::shared_ptr<IRequest>& request) const;
      boost::shared_ptr<IAnswer> deleteRuleLogV2(const boost::shared_ptr<IRequest>& request) const;
      boost::shared_ptr<IAnswer> startRuleV2(const boost::shared_ptr<IRequest>& request) const;
      boost::shared_ptr<IAnswer> stopRuleV2(const boost::shared_ptr<IRequest>& request) const;

      boost::shared_ptr<database::IDataProvider> _dataProvider;
      boost::shared_ptr<automation::IRuleManager> _rulesManager;
      boost::shared_ptr<std::vector<boost::shared_ptr<IRestEndPoint>>> _endPoints;
   };
}
