#include "stdafx.h"
#include "ExportData.h"

#include <archive.h>
#include <archive_entry.h>

#include <cstdint>
#include <fstream>
#include <limits>
#include <memory>
#include <stdexcept>
#include <utility>
#include "i18n/Labels.h"
#include "shared/Log.h"
#include "shared/currentTime/Provider.h"

using namespace task::exportData;

namespace
{
   using CArchivePtr = std::unique_ptr<archive, decltype(&archive_write_free)>;
   using CArchiveEntryPtr = std::unique_ptr<archive_entry, decltype(&archive_entry_free)>;

   std::string getArchiveError(struct archive* archive,
                               const std::string& operation)
   {
      const auto* message = archive_error_string(archive);
      return operation + (message ? ": " + std::string(message) : std::string());
   }
}

CExportData::CExportData(boost::shared_ptr<const IPathProvider> pathProvider,
                         std::unique_ptr<IExportDataHandler> exportDataHandler)
   : _pathProvider(std::move(pathProvider)),
     _exportDataHandler(std::move(exportDataHandler)),
     _fileCountToZip(0),
     _currentFileCount(0),
     _lastProgressSent(-1.0f)
{
}

std::string CExportData::getName() const
{
   return _exportDataHandler->taskName();
}

std::string CExportData::relatedComponent() const
{
   return "yadoms";
}

void CExportData::onSetTaskId(const std::string& taskId)
{
}

void CExportData::onProgressionUpdatedInternal(int remaining,
                                               int total,
                                               float currentPart,
                                               float totalPart,
                                               const std::string& message)
{
   if (!_reportProgressFct)
      return;

   const auto progression = currentPart + (total != 0
                                              ? static_cast<float>(total - remaining) * (totalPart - currentPart) / static_cast<float>(total)
                                              : 0);

   if (static_cast<int>(std::floor(progression)) == static_cast<int>(std::floor(_lastProgressSent + 1.0f)))
      return;

   _lastProgressSent = progression;
   _reportProgressFct(true, progression, message, std::string(), shared::CDataContainer::make());
}

void CExportData::doWork(TaskProgressFunc reportProgressFct)
{
   _reportProgressFct = reportProgressFct;
   doWork(0);
}

bool CExportData::isCancellable() const
{
   return true;
}

void CExportData::doWork(int currentTry)
{
   boost::filesystem::path tempFolder;
   try
   {
      tempFolder = prepare();
      // 0% ==> 1%
      onProgressionUpdatedInternal(0,
                                   100,
                                   0.0f,
                                   1.0f,
                                   i18n::CLabels::ExportDataPrepare);

      _exportDataHandler->collectDataTo(tempFolder,
                                        [this](int percent)
                                        {
                                           // 1% ==> 59%
                                           onProgressionUpdatedInternal(100 - percent,
                                                                        100,
                                                                        1.0f,
                                                                        59.0f,
                                                                        i18n::CLabels::ExportDataCopyFiles);
                                        });

      const auto zipFile = makeZipArchive(tempFolder);
      // 60% ==> 98%
      onProgressionUpdatedInternal(0,
                                   100,
                                   60.0f,
                                   98.0f,
                                   i18n::CLabels::ExportDataCompress);

      cleanup(tempFolder);
      // 99% ==> 100%
      onProgressionUpdatedInternal(0,
                                   100,
                                   99.0f,
                                   100.0f,
                                   i18n::CLabels::ExportDataSuccess);

      return;
   }
   catch (std::exception& ex)
   {
      YADOMS_LOG(error) << "Fail to export data. Abort...";

      // 99% ==> 100%
      onProgressionUpdatedInternal(0,
                                   100,
                                   99.0f,
                                   100.0f,
                                   i18n::CLabels::ExportDataClean);

      if (!tempFolder.empty())
         cleanup(tempFolder);

      ++currentTry;
      if (currentTry >= _exportDataHandler->maxTries())
         throw shared::exception::CException(ex.what());
   }

   doWork(currentTry);
}

boost::filesystem::path CExportData::prepare() const
{
   auto tempFolder = boost::filesystem::temp_directory_path() / "exportData";

   if (!_exportDataHandler->checkEnoughSpace(tempFolder.parent_path()))
   {
      YADOMS_LOG(error) << "No enough space to extract data into " << tempFolder;
      throw shared::exception::CException("No enough space in " + tempFolder.string() + " to extract data");
   }

   if (boost::filesystem::exists(tempFolder))
   {
      YADOMS_LOG(debug) << "Deleting " << tempFolder << " and its content";
      boost::filesystem::remove_all(tempFolder);
      boost::filesystem::remove(tempFolder);
   }

   YADOMS_LOG(debug) << "Create " << tempFolder;
   if (!boost::filesystem::create_directory(tempFolder))
   {
      YADOMS_LOG(error) << "Fail to create folder " << tempFolder;
      throw shared::exception::CException("fail to create export data folder");
   }

   return tempFolder;
}

boost::filesystem::path CExportData::makeZipArchive(const boost::filesystem::path& tempFolder)
{
   // Create if needed the backup folder
   if (!boost::filesystem::exists(_pathProvider->backupPath()))
      boost::filesystem::create_directory(_pathProvider->backupPath());

   // Zip folder content (51 -> 98)
   auto dateAsIsoString = boost::posix_time::to_iso_string(shared::currentTime::Provider().now());
   boost::replace_all(dateAsIsoString, ",", "_");

   auto zipFilenameFinal = _pathProvider->backupPath() /
      (boost::format("%1%_%2%.zip") % _exportDataHandler->taskName() % dateAsIsoString).str();
   const auto zipFilename = _pathProvider->backupPath() /
   (boost::format("%1%_%2%.zip.inprogress") % _exportDataHandler->taskName() %
      dateAsIsoString).str();

   boost::filesystem::remove(zipFilenameFinal);
   boost::filesystem::remove(zipFilename);

   try
   {
      _fileCountToZip = std::count_if(boost::filesystem::recursive_directory_iterator(tempFolder),
                                      boost::filesystem::recursive_directory_iterator(),
                                      static_cast<bool(*)(const boost::filesystem::path&)>(boost::filesystem::is_regular_file));
      _currentFileCount = 0;

      CArchivePtr archive(archive_write_new(), &archive_write_free);
      if (!archive)
         throw std::runtime_error("Failed to allocate ZIP writer");
      if (archive_write_set_format_zip(archive.get()) != ARCHIVE_OK)
         throw std::runtime_error(getArchiveError(archive.get(), "Failed to select ZIP format"));
      if (archive_write_open_filename(archive.get(), zipFilename.string().c_str()) != ARCHIVE_OK)
         throw std::runtime_error(getArchiveError(archive.get(), "Failed to open ZIP archive"));

      for (const auto& sourcePath : boost::filesystem::recursive_directory_iterator(tempFolder))
      {
         const auto status = sourcePath.symlink_status();
         const auto isDirectory = boost::filesystem::is_directory(status);
         const auto isRegularFile = boost::filesystem::is_regular_file(status);
         if (!isDirectory && !isRegularFile)
            throw std::runtime_error("Unsupported export entry: " + sourcePath.path().string());

         const auto relativePath = sourcePath.path().lexically_relative(tempFolder).generic_string();
         CArchiveEntryPtr entry(archive_entry_new(), &archive_entry_free);
         if (!entry)
            throw std::runtime_error("Failed to allocate ZIP entry");
         archive_entry_set_pathname_utf8(entry.get(), relativePath.c_str());
         archive_entry_set_filetype(entry.get(), isDirectory ? AE_IFDIR : AE_IFREG);
         archive_entry_set_perm(entry.get(), isDirectory ? 0755 : 0644);

         std::ifstream input;
         if (isRegularFile)
         {
            const auto fileSize = boost::filesystem::file_size(sourcePath.path());
            if (fileSize > static_cast<std::uintmax_t>(std::numeric_limits<la_int64_t>::max()))
               throw std::runtime_error("Export file is too large for ZIP format: " + sourcePath.path().string());
            archive_entry_set_size(entry.get(), static_cast<la_int64_t>(fileSize));
            input.open(sourcePath.path().string(), std::ios::binary);
            if (!input)
               throw std::runtime_error("Failed to open export file: " + sourcePath.path().string());
         }
         else
         {
            archive_entry_set_size(entry.get(), 0);
         }

         if (archive_write_header(archive.get(), entry.get()) != ARCHIVE_OK)
            throw std::runtime_error(getArchiveError(archive.get(), "Failed to write ZIP entry header"));

         if (isRegularFile)
         {
            char buffer[32768];
            while (input)
            {
               input.read(buffer, sizeof(buffer));
               auto bytesRemaining = static_cast<la_ssize_t>(input.gcount());
               const char* data = buffer;
               while (bytesRemaining > 0)
               {
                  const auto bytesWritten = archive_write_data(archive.get(), data, static_cast<size_t>(bytesRemaining));
                  if (bytesWritten <= 0)
                     throw std::runtime_error(getArchiveError(archive.get(), "Failed to write ZIP entry data"));
                  data += bytesWritten;
                  bytesRemaining -= bytesWritten;
               }
            }
            if (input.bad())
               throw std::runtime_error("Failed to read export file: " + sourcePath.path().string());
         }

         if (archive_write_finish_entry(archive.get()) != ARCHIVE_OK)
            throw std::runtime_error(getArchiveError(archive.get(), "Failed to finish ZIP entry"));

         if (isRegularFile)
         {
            ++_currentFileCount;
            onProgressionUpdatedInternal(_fileCountToZip - _currentFileCount,
                                         _fileCountToZip,
                                         60.0f,
                                         98.0f,
                                         i18n::CLabels::ExportDataCompress);
            YADOMS_LOG(debug) << " ZIP : " << relativePath;
         }
      }

      if (archive_write_close(archive.get()) != ARCHIVE_OK)
         throw std::runtime_error(getArchiveError(archive.get(), "Failed to finalize ZIP archive"));

      // Rename file from "{taskName}_{date}.zip.inprogress" to "{taskName}_{date}.zip"
      boost::filesystem::rename(zipFilename, zipFilenameFinal);
      return zipFilenameFinal;
   }
   catch (std::exception& ex)
   {
      YADOMS_LOG(error) << "Fail to create zip archive: " << ex.what();
      boost::filesystem::remove(zipFilename);
      throw;
   }
}

void CExportData::cleanup(const boost::filesystem::path& tempFolder)
{
   boost::filesystem::remove_all(tempFolder);
   boost::filesystem::remove(tempFolder);
}
