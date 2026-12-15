#pragma once

namespace shared
{
   namespace tools
   {
      //---------------------------------------------
      ///\brief Filesystem helpers
      //---------------------------------------------
      class CFilesystem //TODO faire en sorte que ces fonctions soient utilis�es partout dans le code plut�t que poco ou boost
      {
      public:
         //---------------------------------------------
         ///\brief Make a path relative to another
         ///\param [in] from  The initial path
         ///\param [in] to  The reference path
         ///\return a new path pointing to 'from' and relative to 'to'
         //---------------------------------------------
         static std::filesystem::path makeRelative(const std::filesystem::path& from,
                                                     const std::filesystem::path& to);

         //---------------------------------------------
         ///\brief Return file size
         ///\param filePath File path to return size
         ///\return the size in bytes
         //---------------------------------------------
         static uintmax_t fileSize(const std::filesystem::path& filePath);

         //---------------------------------------------
         ///\brief Compute directory size
         ///\param [in] directory Directory to compute size
         ///\param [in] recurse True to compute directory tree size
         ///\return the size in bytes
         //---------------------------------------------
         static uintmax_t directorySize(const std::filesystem::path& directory,
                                        bool recurse = true);

         //---------------------------------------------
         ///\brief Get a temporary folder
         ///\return The temporary folder path
         //---------------------------------------------   
         static std::filesystem::path createTemporaryFolder();

         //---------------------------------------------
         ///\brief Get a temporary full path filename (file in temporary folder)
         ///\return The temporary filename
         ///\note Doesn't create the file
         //---------------------------------------------   
         static std::filesystem::path createTemporaryFilename();

         //---------------------------------------------
         ///\brief Check if a file/directory exists
         ///\param [in] path     The file/directory path to check
         ///\return true if exists, else false
         //---------------------------------------------   
         static bool exists(const std::string& path);

         //---------------------------------------------
         ///\brief Check if a file/directory exists
         ///\param [in] path     The file/directory path to check
         ///\return true if exists, else false
         //---------------------------------------------   
         static bool exists(const std::filesystem::path& path);

         //---------------------------------------------
         ///\brief Copy the directory content to a destination
         ///\param [in] sourceDirectory   The source directory (the directory itself is not copied; only its content)
         ///\param [in] destination       The destination directory 
         //---------------------------------------------   
         static void copyDirectoryContentTo(const std::filesystem::path& sourceDirectory,
                                            const std::filesystem::path& destination);

         //---------------------------------------------
         ///\brief Copy the directory content to a destination recursively,
         ///\param [in] source            The source directory (the directory itself is not copied; only its content) => must exist
         ///\param [in] destination       The destination directory => must NOT exists
         ///\return true for success, false for other cases
         // example
         //
         //  folderA / file1
         //          / file2
         //          / folder1
         //                / file 3
         //                / file 4
         //
         // copyDir(folderA, anyDestination)
         //  anyDestination   / file1
         //                   / file2
         //                   / folder1
         //                      / file 3
         //                      / file 4
         //
         //---------------------------------------------   
         static bool copyDirectoryRecursivelyTo(const std::filesystem::path& source,
                                                const std::filesystem::path& destination);

         //---------------------------------------------
         ///\brief Remove a file/directory 
         ///\param [in] path     The file/directory path to delete
         ///\param [in] recursive     if true remove directory content (only available for directories; ignored for files)
         //---------------------------------------------   
         static void remove(const std::filesystem::path& path,
                            bool recursive = true);

         //---------------------------------------------
         ///\brief Rename a file/directory
         ///\param [in] source            The source file/directory
         ///\param [in] destination       The destination directory 
         //---------------------------------------------   
         static void rename(const std::filesystem::path& source,
                            const std::filesystem::path& destination);

         //---------------------------------------------
         ///\brief Set file as executable
         ///\param [in] file              The file to add executable attribute
         //---------------------------------------------   
         static void makeExecutable(const std::filesystem::path& file);
      };
   } // namespace tools 
} // namespace shared
