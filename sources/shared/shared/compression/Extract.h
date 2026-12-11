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

      static boost::filesystem::path here(const boost::filesystem::path& compressedFile);

      static boost::filesystem::path to(const boost::filesystem::path& compressedFile,
                                        const boost::filesystem::path& extractPath);
   };
}
