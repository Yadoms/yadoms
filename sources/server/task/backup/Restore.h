#pragma once
#include "task/ITask.h"
#include "IPathProvider.h"
#include <Poco/Zip/ZipLocalFileHeader.h>

namespace task::backup
{
   //------------------------------------------
   ///\brief   Restore backup task
   //-----------------------------------------
   class CRestore final : public ITask
   {
   public:
      explicit CRestore(std::string backupFileName,
                        boost::shared_ptr<const IPathProvider> pathProvider);
      ~CRestore() override = default;

      CRestore(const CRestore&) = delete;
      CRestore(CRestore&&) = delete;
      CRestore& operator=(const CRestore&) = delete;
      CRestore& operator=(CRestore&&) = delete;

      // ITask implementation
      std::string getName() const override;
      std::string relatedComponent() const override;
      void onSetTaskId(const std::string& taskId) override;
      void doWork(TaskProgressFunc pFunctor) override;
      bool isCancellable() const override;
      // [END] ITask implementation

   private:
      static void notifyProgress(const TaskProgressFunc& pFunctor,
                                 int progressPercentage,
                                 const std::string& message);
      static void runRestoreScript(const boost::filesystem::path& tempDirectory);
      static void restartYadoms();

      const std::string _backupFileName;
      boost::shared_ptr<const IPathProvider> _pathProvider;
   };
}
