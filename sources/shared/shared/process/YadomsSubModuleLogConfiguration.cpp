#include "stdafx.h"
#include "YadomsSubModuleLogConfiguration.h"
#include <shared/Log.h>

namespace shared
{
	namespace process
	{
		CYadomsSubModuleLogConfiguration::CYadomsSubModuleLogConfiguration() = default;
		CYadomsSubModuleLogConfiguration::~CYadomsSubModuleLogConfiguration() = default;

		void CYadomsSubModuleLogConfiguration::configure(const std::string& logLevel,
																		 boost::filesystem::path& logfilepath)
		{
			shared::CLog::configure(logLevel, logfilepath.string(), false);
		}
	}
} // namespace shared::process


