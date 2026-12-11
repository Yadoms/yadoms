#pragma once
#include "IProcess.h"
#include "ICommandLine.h"
#include "IProcessObserver.h"
#include "IExternalProcessLogger.h"
#include <memory>

namespace shared
{
   namespace process
   {
      //--------------------------------------------------------------
      /// \brief	Python executable
      //--------------------------------------------------------------
      class CProcess : public IProcess
      {
      public:
         //--------------------------------------------------------------
         /// \brief	Constructor
         /// \param[in] commandLine             Process command line
         /// \param[in] processObserver         The process life observer (can be NULL is no observer needed)
         /// \param[in] logger                  The logger to use for standard outputs
         /// \throw CProcessException if error
         //--------------------------------------------------------------
         CProcess(boost::shared_ptr<ICommandLine> commandLine,
                  boost::shared_ptr<IProcessObserver> processObserver,
                  boost::shared_ptr<IExternalProcessLogger> logger);


         //--------------------------------------------------------------
         /// \brief	Destructor
         //--------------------------------------------------------------
         virtual ~CProcess();

         // shared::process::IProcess Implementation
         void kill() override;
         int getReturnCode() const override;
         std::string getError() const override;
         // [END] shared::process::IProcess Implementation

      private:
         class CProcessImpl;
         std::unique_ptr<CProcessImpl> m_impl;
      };
   }
} // namespace shared::process


