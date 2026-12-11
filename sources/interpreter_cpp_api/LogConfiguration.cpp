#include "stdafx.h"
#include "LogConfiguration.h"
#include <shared/Log.h>

namespace interpreter_cpp_api
{
	CLogConfiguration::CLogConfiguration() = default;
	CLogConfiguration::~CLogConfiguration() = default;

	void CLogConfiguration::configure(const std::string& logLevel,
												 boost::filesystem::path& logfilepath)
	{
		shared::CLog::configure(logLevel, logfilepath.string(), false);
	}
} // namespace interpreter_cpp_api
