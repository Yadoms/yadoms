#include "stdafx.h"
#include "PythonCommandLine.h"


CPythonCommandLine::CPythonCommandLine(const std::filesystem::path& executablePath,
                                       const std::filesystem::path& workingDirectory,
                                       const std::vector<std::string>& parameters)
   : m_executable(executablePath),
     m_workingDirectory(workingDirectory),
     m_args(parameters)
{
}

CPythonCommandLine::~CPythonCommandLine()
{
}

const std::filesystem::path& CPythonCommandLine::executable() const
{
   return m_executable;
}

const std::filesystem::path& CPythonCommandLine::workingDirectory() const
{
   return m_workingDirectory;
}

const std::vector<std::string>& CPythonCommandLine::args() const
{
   return m_args;
}

