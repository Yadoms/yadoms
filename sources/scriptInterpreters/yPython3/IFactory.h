#pragma once
#include "IPythonExecutable.h"
#include <shared/process/IProcess.h>
#include <shared/script/yInterpreterApi/IYInterpreterApi.h>


// Shortcut to yInterpreterApi namespace
namespace yApi = shared::script::yInterpreterApi;

class IFactory
{
public:
   virtual ~IFactory()
   {
   }

   virtual boost::shared_ptr<IPythonExecutable> createPythonExecutable(const std::string& pythonForcedPath) const = 0;
   virtual boost::shared_ptr<shared::process::IProcess> createScriptProcess(int scriptInstanceId,
                                                                            const std::filesystem::path& scriptPath,
                                                                            boost::shared_ptr<IPythonExecutable> pythonExecutable,
                                                                            const std::filesystem::path& interpreterPath,
                                                                            const std::string& scriptApiId,
                                                                            const std::filesystem::path& scriptLogPath,
                                                                            boost::function3<void, bool, int, const std::string&> onInstanceStateChangedFct) const = 0;
};
