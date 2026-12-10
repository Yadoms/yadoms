#pragma once
#include <Poco/Zip/ZipLocalFileHeader.h>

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

      boost::filesystem::path here(const boost::filesystem::path& compressedFile);

      boost::filesystem::path to(const boost::filesystem::path& compressedFile,
                                 const boost::filesystem::path& extractPath);

   private:
      void onDecompressError(const void* pSender,
                             std::pair<const Poco::Zip::ZipLocalFileHeader, const std::string>& info);

      bool _unzipError;
      std::string _unzipErrorMessage;
   };
}