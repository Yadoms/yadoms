#pragma once
#include "pluginSystem/Manager.h"
#include "ITranslator.h"

namespace i18n
{
   //-----------------------------------------------------------------------------
   /// \brief Translator of internal labels (from shared and server)
   //----------------------------------------------------------------------------
   class CTranslator final : public ITranslator
   {
   public:
      CTranslator();

      void setPluginManager(const std::shared_ptr<pluginSystem::CManager>& pluginManager);

      const std::string translate(const std::string& labelId,
                                  const std::vector<std::string>& locales) const override;
      std::string translate(const std::string& labelId,
                            const std::map<std::string, std::string>& labelData,
                            const std::vector<std::string>& locales) const override;

   private:
      using Dictionnary = std::map<std::string, std::string>;

      /// \brief Try to translate a key for multiple locales, if not found, return the key
      const std::string& translateCommonLabel(const std::string& key,
                                              const std::vector<std::string>& locales) const;

      std::string translateLabelId(const std::string& labelId,
                                   const std::vector<std::string>& locales) const;


      /// @brief Replace keys in input string with values from replacements map
      /// @param label Input string containing keys to replace
      /// @param data Map containing replacement strings
      /// @param keyEncapsulationStartToken Token starting the key in input string
      /// @param keyEncapsulationendToken Token ending the key in input string
      /// @example :
      /// input = "Replace {{first}} and {{second}} in my string"
      /// replacement = { { "first": "value1" }, { "second": "value2" } }
      /// ==> returns "Replace value1 and value2 in my string"
      static std::string applyData(const std::string& label,
                                   const std::map<std::string, std::string>& data,
                                   const std::string& keyEncapsulationStartToken = "{{",
                                   const std::string& keyEncapsulationendToken = "}}");


      void loadCommonDictionnaryEn();
      void loadCommonDictionnaryFr();

      void loadCommonDictionnaries();

      Dictionnary _dictionaryEn{};
      Dictionnary _dictionaryFr{};

      std::map<std::string /*locale ("fr", "en", ...)*/, Dictionnary> _dictionnaries{};

      std::shared_ptr<pluginSystem::CManager> _pluginManager;
   };
}
