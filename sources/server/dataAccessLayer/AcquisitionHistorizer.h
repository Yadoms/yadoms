#pragma once
#include "IAcquisitionHistorizer.h"
#include "database/IDataProvider.h"

namespace dataAccessLayer
{
   class CAcquisitionHistorizer final : public IAcquisitionHistorizer
   {
   public:
      explicit CAcquisitionHistorizer(const boost::shared_ptr<database::IDataProvider>& dataProvider);

      CAcquisitionHistorizer(const CAcquisitionHistorizer&) = delete;
      CAcquisitionHistorizer(CAcquisitionHistorizer&&) = delete;
      CAcquisitionHistorizer& operator=(const CAcquisitionHistorizer&) = delete;
      CAcquisitionHistorizer& operator=(CAcquisitionHistorizer&&) = delete;

      ~CAcquisitionHistorizer() override = default;

      void saveData(int keywordId,
                    const shared::plugin::yPluginApi::historization::IHistorizable& data) override;
      void saveData(std::vector<int> keywordIdVect,
                    const std::vector<boost::shared_ptr<const shared::plugin::yPluginApi::historization::IHistorizable>>& dataVect) override;

   private:
      boost::shared_ptr<database::entities::CAcquisition> saveData(
         int keywordId,
         const shared::plugin::yPluginApi::historization::IHistorizable& data,
         boost::posix_time::ptime& dataTime) const;
      std::vector<boost::shared_ptr<database::entities::CAcquisitionSummary>> saveDataSummary(
         int keywordId,
         const shared::plugin::yPluginApi::historization::IHistorizable& data,
         boost::posix_time::ptime& dataTime) const;

      boost::shared_ptr<database::IDataProvider> _dataProvider;
   };
}
