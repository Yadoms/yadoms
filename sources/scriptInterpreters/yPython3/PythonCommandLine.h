#pragma once
#include <shared/process/ICommandLine.h>


//--------------------------------------------------------------
/// \brief	Command line generator
//--------------------------------------------------------------
class CPythonCommandLine : public shared::process::ICommandLine
{
public:
   //--------------------------------------------------------------
   /// \brief	Constructor
   /// \param[in] executablePath    The Python executable path (without directory if in system path)
   /// \param[in] workingDirectory  From where to start Python
   /// \param[in] parameters        The command line arguments
   //--------------------------------------------------------------
   CPythonCommandLine(const std::filesystem::path& executablePath,
                      const std::filesystem::path& workingDirectory,
                      const std::vector<std::string>& parameters);

   //--------------------------------------------------------------
   /// \brief	Destructor
   //--------------------------------------------------------------
   virtual ~CPythonCommandLine();

   // ICommandLine Implementation
   const std::filesystem::path& executable() const override;
   const std::filesystem::path& workingDirectory() const override;
   const std::vector<std::string>& args() const override;
   // [END] ICommandLine Implementation

private:
   const std::filesystem::path m_executable;
   const std::filesystem::path m_workingDirectory;
   const std::vector<std::string> m_args;
};

