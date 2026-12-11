#include "stdafx.h"
#include "Extract.h"
#include <archive.h>
#include <archive_entry.h>
#include <boost/algorithm/string/predicate.hpp>
#include <shared/exception/Extract.hpp>
#include <shared/exception/NotSupported.hpp>

#include <memory>

namespace
{
   using CArchivePtr = std::unique_ptr<archive, decltype(&archive_read_free)>;

   std::string getArchiveError(struct archive* archive,
                               const std::string& operation)
   {
      const auto* message = archive_error_string(archive);
      return operation + (message ? ": " + std::string(message) : std::string());
   }

   boost::filesystem::path getSafeEntryPath(const char* entryName)
   {
      if (!entryName || !*entryName)
         throw shared::exception::CExtract("Archive contains an entry with an empty path");

      std::string normalizedName(entryName);
      std::replace(normalizedName.begin(), normalizedName.end(), '\\', '/');
      const boost::filesystem::path relativePath(normalizedName);
      if (relativePath.is_absolute() || relativePath.has_root_name() || relativePath.has_root_directory())
         throw shared::exception::CExtract("Archive contains an absolute entry path: " + normalizedName);

      const auto normalizedPath = relativePath.lexically_normal();
      for (const auto& component : normalizedPath)
      {
         if (const auto componentName = component.string();
            componentName == ".." || componentName.find(':') != std::string::npos)
            throw shared::exception::CExtract("Archive entry path escapes the extraction directory: " + normalizedName);
      }
      if (normalizedPath.empty() || normalizedPath == ".")
         throw shared::exception::CExtract("Archive contains an invalid entry path: " + normalizedName);

      return normalizedPath;
   }

   void ensureSafeDirectories(const boost::filesystem::path& extractionRoot,
                              const boost::filesystem::path& relativePath)
   {
      auto currentPath = extractionRoot;
      for (const auto& component : relativePath.parent_path())
      {
         currentPath /= component;
         boost::system::error_code error;
         const auto status = boost::filesystem::symlink_status(currentPath, error);
         if (!error && boost::filesystem::is_symlink(status))
            throw shared::exception::CExtract("Archive entry traverses a symbolic link: " + currentPath.string());
         if (error && error != boost::system::errc::no_such_file_or_directory)
            throw boost::filesystem::filesystem_error("Failed to inspect extraction path", currentPath, error);
         if (!boost::filesystem::exists(status))
            boost::filesystem::create_directory(currentPath);
         else if (!boost::filesystem::is_directory(status))
            throw shared::exception::CExtract("Archive entry parent is not a directory: " + currentPath.string());
      }
   }
}

using namespace shared::compression;

CExtract::CExtract() = default;

boost::filesystem::path CExtract::here(const boost::filesystem::path& compressedFile)
{
   return to(compressedFile,
             compressedFile.parent_path() / compressedFile.stem());
}

boost::filesystem::path CExtract::to(const boost::filesystem::path& compressedFile,
                                     const boost::filesystem::path& extractPath)
{
   if (const auto filename = compressedFile.filename().string();
      !boost::iends_with(filename, ".zip") && !boost::iends_with(filename, ".tar.gz"))
      throw exception::CNotSupported(
         "Invalid extension package : " + compressedFile.string() + ". Only zip or tar.gz supported. " +
         compressedFile.extension().string());

   CArchivePtr reader(archive_read_new(), &archive_read_free);
   if (!reader)
      throw exception::CExtract("Failed to allocate archive reader");
   if (archive_read_support_filter_all(reader.get()) != ARCHIVE_OK ||
      archive_read_support_format_zip(reader.get()) != ARCHIVE_OK ||
      archive_read_support_format_tar(reader.get()) != ARCHIVE_OK)
      throw exception::CExtract(getArchiveError(reader.get(), "Failed to configure archive reader"));
   if (archive_read_open_filename(reader.get(), compressedFile.string().c_str(), 10240) != ARCHIVE_OK)
      throw exception::CExtract(getArchiveError(reader.get(), "Failed to open archive"));

   boost::filesystem::create_directories(extractPath);
   const auto extractionRoot = boost::filesystem::canonical(extractPath);
   archive_entry* entry = nullptr;
   int status;
   while ((status = archive_read_next_header(reader.get(), &entry)) == ARCHIVE_OK)
   {
      const auto relativePath = getSafeEntryPath(archive_entry_pathname(entry));
      const auto outputPath = extractionRoot / relativePath;
      ensureSafeDirectories(extractionRoot, relativePath);

      const auto fileType = archive_entry_filetype(entry);
      if (fileType == AE_IFDIR)
      {
         boost::system::error_code error;
         const auto currentStatus = boost::filesystem::symlink_status(outputPath, error);
         if (!error && boost::filesystem::is_symlink(currentStatus))
            throw exception::CExtract("Archive entry is a symbolic link: " + outputPath.string());
         if (error && error != boost::system::errc::no_such_file_or_directory)
            throw boost::filesystem::filesystem_error("Failed to inspect extraction path", outputPath, error);
         if (!boost::filesystem::exists(currentStatus))
            boost::filesystem::create_directory(outputPath);
         else if (!boost::filesystem::is_directory(currentStatus))
            throw exception::CExtract("Archive directory conflicts with an existing file: " + outputPath.string());
         if (archive_read_data_skip(reader.get()) != ARCHIVE_OK)
            throw exception::CExtract(getArchiveError(reader.get(), "Failed to skip archive directory"));
         continue;
      }
      if (fileType != AE_IFREG || archive_entry_symlink(entry) || archive_entry_hardlink(entry))
         throw exception::CExtract("Archive contains an unsupported entry type: " + relativePath.string());

      boost::system::error_code outputStatusError;
      const auto outputStatus = boost::filesystem::symlink_status(outputPath, outputStatusError);
      if (!outputStatusError && boost::filesystem::is_symlink(outputStatus))
         throw exception::CExtract("Archive file would overwrite a symbolic link: " + outputPath.string());
      if (outputStatusError && outputStatusError != boost::system::errc::no_such_file_or_directory)
         throw boost::filesystem::filesystem_error("Failed to inspect extraction path", outputPath, outputStatusError);
      if (!outputStatusError && boost::filesystem::exists(outputStatus) && !boost::filesystem::is_regular_file(outputStatus))
         throw exception::CExtract("Archive file conflicts with an existing non-file: " + outputPath.string());

      std::ofstream output(outputPath.string(), std::ios::binary | std::ios::trunc);
      if (!output)
         throw exception::CExtract("Failed to create extracted file: " + outputPath.string());

      char buffer[32768];
      la_ssize_t bytesRead;
      while ((bytesRead = archive_read_data(reader.get(), buffer, sizeof(buffer))) > 0)
      {
         output.write(buffer, static_cast<std::streamsize>(bytesRead));
         if (!output)
            throw exception::CExtract("Failed to write extracted file: " + outputPath.string());
      }
      if (bytesRead < 0)
         throw exception::CExtract(getArchiveError(reader.get(), "Failed to read archive entry"));
   }

   if (status != ARCHIVE_EOF)
      throw exception::CExtract(getArchiveError(reader.get(), "Failed to read archive header"));
   if (archive_read_close(reader.get()) != ARCHIVE_OK)
      throw exception::CExtract(getArchiveError(reader.get(), "Failed to close archive"));

   return extractPath;
}
