#pragma once
#include "shared/DataContainer.h"

namespace i18n
{
   //-----------------------------------------------------------------------------
   /// \brief Translater of internal labels (from shared and server)
   //----------------------------------------------------------------------------
   class CTranslater final
   {
   public:
      using Dictionnary = std::map<std::string, std::string>;

      /// \brief Try to translate a key for a given locale, if not found, return an empty string
      static const std::string& tryToTranslate(const std::string& key,
                                               const std::string& locale);

      /// \brief Try to translate a key for multiple locales, if not found, return an empty string
      static const std::string& tryToTranslate(const std::string& key,
                                               const std::vector<std::string>& locales);

      /// \brief Translate a key for for a given locale, if not found, return the key
      static const std::string& translate(const std::string& key,
                                          const std::string& locale);

   private:
      static void loadDictionnaryEn();
      static void loadDictionnaryFr();

      static void loadDictionnaries();

      static inline Dictionnary _dictionaryEn{}; // NOLINT(bugprone-throwing-static-initialization, clang-diagnostic-unique-object-duplication)
      static inline Dictionnary _dictionaryFr{}; // NOLINT(bugprone-throwing-static-initialization, clang-diagnostic-unique-object-duplication)

      static inline std::map<std::string /*locale ("fr", "en", ...)*/, Dictionnary> _dictionnaries{}; // NOLINT(bugprone-throwing-static-initialization, clang-diagnostic-unique-object-duplication)
      static inline std::mutex _initDictionnariesMutex{}; // NOLINT(bugprone-throwing-static-initialization, clang-diagnostic-unique-object-duplication)
   };
}
