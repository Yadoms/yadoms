#include "stdafx.h"
#include "ScriptLogger.h"
#include <shared/Log.h>
#include <shared/StringExtension.h>
#include <spdlog/logger.h>
#include "spdlogWeeklyLogger.h"

namespace interpreter_cpp_api
{
	CScriptLogger::CScriptLogger(const int scriptInstanceId,
										  const boost::filesystem::path& scriptLogPath)
		: m_loggerName("Rule." + std::to_string(scriptInstanceId)),
		  m_scriptLogPath(scriptLogPath)
	{
		const auto directory = scriptLogPath.parent_path();
		if (!boost::filesystem::exists(directory) && !boost::filesystem::create_directories(directory))
			throw std::runtime_error(std::string("Cannot create directory ") + directory.string());
		m_logger = createLogger();
	}

	CScriptLogger::~CScriptLogger()
	{
		m_logger.reset();
	}

	std::shared_ptr<spdlog::logger> CScriptLogger::createLogger() const
	{
		auto sink = std::make_shared<spdlogWeeklyFileSink_mt>(m_scriptLogPath.string(),
                                                            spdlogWeekDay::Monday,
                                                            0, 
                                                            0, 
                                                            false,
                                                            7);
		sink->set_pattern("%a, %H:%M:%S : [%l] : %v");
		auto logger = std::make_shared<spdlog::logger>(m_loggerName, sink);
		logger->set_level(spdlog::level::info);
		return logger;
	}

	void CScriptLogger::init()
	{
	}

	void CScriptLogger::information(const std::string& line)
	{
		boost::lock_guard<boost::recursive_mutex> lock(m_logMutex);
		m_logger->info("{}", shared::CStringExtension::removeEol(line));
	}

	void CScriptLogger::error(const std::string& line)
	{
		boost::lock_guard<boost::recursive_mutex> lock(m_logMutex);
		m_logger->error("{}", shared::CStringExtension::removeEol(line));
	}

	void CScriptLogger::purgeLogFile()
	{
		boost::lock_guard<boost::recursive_mutex> lock(m_logMutex);
		m_logger->flush();
		m_logger.reset();
		purgeLogFile(m_scriptLogPath.parent_path());
		m_logger = createLogger();
	}

	void CScriptLogger::purgeLogFile(const boost::filesystem::path& scriptLogDirectory)
	{
		// Remove current and rotated files
		for (auto& entry : boost::make_iterator_range(boost::filesystem::directory_iterator(scriptLogDirectory), {}))
		{
			try
			{
				boost::filesystem::remove_all(entry);
			}
			catch (std::exception& exception)
			{
				YADOMS_LOG(warning) << "CScriptLogger::purgeLogFile : Unable to delete " << entry << "file, " << exception.what();
			}
		}
	}
} // namespace interpreter_cpp_api	


