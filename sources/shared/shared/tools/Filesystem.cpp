#include "stdafx.h"
#include "Filesystem.h"
#include "Random.h"

#include "shared/Log.h"


namespace shared
{
   namespace tools
   {
      std::filesystem::path CFilesystem::makeRelative(const std::filesystem::path& from,
                                                        const std::filesystem::path& to)
      {
         // Start at the root path and while they are the same then do nothing then when they first
         // diverge take the entire from path, swap it with '..' segments, and then append the remainder of the to path.
         auto fromIter = from.begin();
         auto toIter = to.begin();

         // Loop through both while they are the same to find nearest common directory
         while (fromIter != from.end() && toIter != to.end() && (*toIter) == (*fromIter))
         {
            ++toIter;
            ++fromIter;
         }

         // Replace from path segments with '..' (from => nearest common directory)
         std::filesystem::path finalPath;
         while (fromIter != from.end())
         {
            finalPath /= "..";
            ++fromIter;
         }

         // Append the remainder of the to path (nearest common directory => to)
         while (toIter != to.end())
         {
            finalPath /= *toIter;
            ++toIter;
         }

         return finalPath;
      }

      uintmax_t CFilesystem::fileSize(const std::filesystem::path& filePath)
      {
         return file_size(filePath);
      }

      uintmax_t CFilesystem::directorySize(const std::filesystem::path& directory,
                                           bool recurse)
      {
         uintmax_t size = 0;

         const auto& path = directory;
         for (auto itDir = std::filesystem::directory_iterator(path); itDir != std::filesystem::directory_iterator(); ++itDir)
         {
            if (is_directory(*itDir))
            {
               if (recurse)
                  size += directorySize(*itDir, true);

               continue;
            }
            size += file_size(*itDir);
         }
         return size;
      }


      std::filesystem::path CFilesystem::createTemporaryFolder()
      {
         const auto tempPath = std::filesystem::temp_directory_path() / CRandom::generateUUID();
         create_directories(tempPath);
         return tempPath;
      }

      std::filesystem::path CFilesystem::createTemporaryFilename()
      {
         const auto tempPath = std::filesystem::temp_directory_path();
         create_directories(tempPath);
         return tempPath / CRandom::generateUUID();
      }

      bool CFilesystem::exists(const std::string& path)
      {
         return std::filesystem::exists(path);
      }

      bool CFilesystem::exists(const std::filesystem::path& path)
      {
         return std::filesystem::exists(path);
      }

      void CFilesystem::copyDirectoryContentTo(const std::filesystem::path& sourceDirectory,
                                               const std::filesystem::path& destination)
      {
         if (!std::filesystem::exists(sourceDirectory) || !is_directory(sourceDirectory))
            throw std::runtime_error(
               "Copy directory failed : The folder (" + sourceDirectory.string() +
               ") to copy do not exists or is not a directory");

         if (!std::filesystem::exists(destination))
            if (!create_directory(destination))
               throw std::runtime_error(
                  "Copy directory failed : destination directory " + destination.string() + " must exist");

         for (std::filesystem::directory_iterator file(sourceDirectory);
              file != std::filesystem::directory_iterator();
              ++file)
         {
            try
            {
               auto current(file->path());
               if (is_directory(current))
               {
                  // Found directory: Recursion
                  copyDirectoryContentTo(current, destination / current.filename());
               }
               else
               {
                  // Found file: Copy
                  copy_file(current, destination / current.filename(), std::filesystem::copy_options::overwrite_existing);
               }
            }
            catch (std::filesystem::filesystem_error const& e)
            {
               throw std::runtime_error(std::string("Copy directory failed : ") + e.what());
            }
         }
      }

      bool CFilesystem::copyDirectoryRecursivelyTo(const std::filesystem::path& source,
                                                   const std::filesystem::path& destination)
      {
         try
         {
            // Check whether the function call is valid
            if (!std::filesystem::exists(source) || !is_directory(source))
            {
               YADOMS_LOG(error) << "[CFilesystem::copyDir] : Source directory " << source.string() <<
                  " does not exist or is not a directory.";
               return false;
            }
            if (std::filesystem::exists(destination))
            {
               YADOMS_LOG(error) << "[CFilesystem::copyDir] : Destination directory " << destination.string() <<
                  " already exists.";
               return false;
            }
            // Create the destination directory
            if (!create_directory(destination))
            {
               YADOMS_LOG(error) << "[CFilesystem::copyDir] : Unable to create destination directory" << destination.
                  string();
               return false;
            }
         }
         catch (std::filesystem::filesystem_error const& e)
         {
            YADOMS_LOG(error) << "[CFilesystem::copyDir] : " << e.what();
            return false;
         }
         // Iterate through the source directory
         for (std::filesystem::directory_iterator file(source); file != std::filesystem::directory_iterator(); ++file)
         {
            try
            {
               auto current(file->path());
               if (is_directory(current))
               {
                  // Found directory: Recursion
                  if (!copyDirectoryRecursivelyTo(current, destination / current.filename()))
                  {
                     return false;
                  }
               }
               else
               {
                  // Found file: Copy
                  copy_file(current, destination / current.filename(), std::filesystem::copy_options::overwrite_existing);
               }
            }
            catch (std::filesystem::filesystem_error const& e)
            {
               YADOMS_LOG(error) << "[CFilesystem::copyDir] : " << e.what();
            }
         }
         return true;
      }

      void CFilesystem::remove(const std::filesystem::path& path,
                               bool recursive)
      {
         if (!exists(path))
            return;

         if (recursive)
            std::filesystem::remove_all(path);
         else
            std::filesystem::remove(path);
      }

      void CFilesystem::rename(const std::filesystem::path& source,
                               const std::filesystem::path& destination)
      {
         return std::filesystem::rename(source, destination);
      }

      void CFilesystem::makeExecutable(const std::filesystem::path& file)
      {
         std::filesystem::permissions(file,
                                      std::filesystem::perms::owner_exec | std::filesystem::perms::group_exec,
                                      std::filesystem::perm_options::add);
      }
   } // namespace tools 
} // namespace shared
