#pragma once

namespace shared::compression
{
   //--------------------------------------------------------------
   /// \brief	Archive extraction
   //--------------------------------------------------------------
   class CExtract
   {
   public:
      CExtract();
      virtual ~CExtract() = default;

      static std::filesystem::path here(const std::filesystem::path& compressedFile);

      static std::filesystem::path to(const std::filesystem::path& compressedFile,
                                        const std::filesystem::path& extractPath);
   };
}
