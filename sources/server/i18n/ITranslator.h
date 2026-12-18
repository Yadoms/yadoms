#pragma once
#include <string>
#include <vector>

namespace i18n
{
   class ITranslator
   {
   public:
      virtual ~ITranslator() = default;

      ITranslator() = default;
      ITranslator(ITranslator&&) = delete;
      ITranslator(const ITranslator&) = delete;
      ITranslator& operator=(ITranslator&&) = delete;
      ITranslator& operator=(const ITranslator&) = delete;

      /// \brief Translate from full qualified label ID
      virtual const std::string translate(const std::string& labelId,
                                          const std::vector<std::string>& acceptLanguages) const = 0;


      /// \brief Translate from full qualified label ID + data
      virtual std::string translate(const std::string& labelId,
                                    const std::map<std::string, std::string>& labelData,
                                    const std::vector<std::string>& locales) const =0;
   };
}
