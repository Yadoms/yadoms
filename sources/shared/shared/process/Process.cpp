#include "stdafx.h"
#include "Process.h"
#include <boost/asio/io_context.hpp>
#include <boost/asio/readable_pipe.hpp>
#include <boost/process.hpp>
#include <chrono>
#include <functional>
#include <thread>
#include <shared/Log.h>
#if defined(WIN32) || defined(_WIN32)
#include <windows.h>
#endif

namespace shared
{
	namespace process
	{
		class CProcess::CProcessImpl
		{
		public:
			CProcessImpl(boost::shared_ptr<ICommandLine> commandLine,
							 boost::shared_ptr<IProcessObserver> processObserver,
							 boost::shared_ptr<IExternalProcessLogger> logger)
				: m_commandLine(std::move(commandLine)),
				  m_processObserver(std::move(processObserver)),
				  m_returnCode(0),
				  m_lastError(boost::make_shared<std::string>())
			{
				start(logger);
			}

			~CProcessImpl()
			{
				kill();
				if (m_processMonitorThread && m_processMonitorThread->joinable())
					m_processMonitorThread->join();
			}

			void kill()
			{
				try
				{
					boost::lock_guard<boost::recursive_mutex> lock(m_processMutex);
					boost::system::error_code ec;
					if (m_process && m_process->running(ec))
					{
						m_process->terminate(ec);
						const auto timeout = std::chrono::steady_clock::now() + std::chrono::seconds(10);
						while (m_process->running(ec))
						{
							if (std::chrono::steady_clock::now() > timeout)
							{
								YADOMS_LOG(error) << "Process " << m_commandLine->executable() << " (pid " << m_process->id()
														<< ") doesn't end after kill";
								return;
							}
							std::this_thread::sleep_for(std::chrono::milliseconds(100));
						}
					}
				}
				catch (const std::exception&) {}

				if (m_processMonitorThread && m_processMonitorThread->joinable())
					m_processMonitorThread->join();
			}

			int getReturnCode() const { return m_returnCode; }
			std::string getError() const { return *m_lastError; }

		private:
			void start(boost::shared_ptr<IExternalProcessLogger> logger)
			{
				boost::lock_guard<boost::recursive_mutex> lock(m_processMutex);
				try
				{
					YADOMS_LOG(debug) << "Start process " << m_commandLine->executable() << " from " << m_commandLine->workingDirectory();

					auto executable = m_commandLine->executable();
					if (!executable.has_parent_path() &&
						(m_commandLine->workingDirectory().empty() ||
						 !std::filesystem::exists(m_commandLine->workingDirectory() / executable)))
					{
						const auto found = boost::process::environment::find_executable(boost::filesystem::path(executable.native()));
						if (!found.empty())
							executable = std::filesystem::path(found.native());
					}

					const boost::filesystem::path boostExecutable(executable.native());
					const boost::filesystem::path boostWorkingDir(m_commandLine->workingDirectory().native());

#if defined(WIN32) || defined(_WIN32)
					// Inherit CTRL+C ignore flag in child processes so Ctrl-C in Yadoms console
					// doesn't abruptly terminate plugins with 0xC000013A before clean IPC shutdown.
					struct CScopedIgnoreCtrlC
					{
						CScopedIgnoreCtrlC() { SetConsoleCtrlHandler(nullptr, TRUE); }
						~CScopedIgnoreCtrlC() { SetConsoleCtrlHandler(nullptr, FALSE); }
					} ignoreCtrlCGuard;
#endif
					if (logger)
					{
						auto outPipe = std::make_shared<boost::asio::readable_pipe>(m_ioContext);
						auto errPipe = std::make_shared<boost::asio::readable_pipe>(m_ioContext);
						if (boostWorkingDir.empty())
						{
							m_process = std::make_unique<boost::process::process>(
								m_ioContext,
								boostExecutable,
								m_commandLine->args(),
								boost::process::process_stdio{{}, *outPipe, *errPipe});
						}
						else
						{
							m_process = std::make_unique<boost::process::process>(
								m_ioContext,
								boostExecutable,
								m_commandLine->args(),
								boost::process::process_start_dir(boostWorkingDir),
								boost::process::process_stdio{{}, *outPipe, *errPipe});
						}
						m_stdoutThread = boost::make_shared<boost::thread>(stdOutRedirectWorker, outPipe, logger);
						m_stderrThread = boost::make_shared<boost::thread>(stdErrRedirectWorker, errPipe, logger, m_lastError);
					}
					else
					{
						if (boostWorkingDir.empty())
						{
							m_process = std::make_unique<boost::process::process>(
								m_ioContext,
								boostExecutable,
								m_commandLine->args());
						}
						else
						{
							m_process = std::make_unique<boost::process::process>(
								m_ioContext,
								boostExecutable,
								m_commandLine->args(),
								boost::process::process_start_dir(boostWorkingDir));
						}
					}

					if (m_processObserver)
						m_processMonitorThread = boost::make_shared<boost::thread>(&CProcessImpl::monitorThreaded, this);
				}
				catch (const std::exception& ex)
				{
					throw std::runtime_error(std::string("Unable to start process, ") + ex.what());
				}
			}

			void monitorThreaded()
			{
				m_processObserver->onStart();
				boost::system::error_code ec;
				boost::process::native_exit_code_type nativeExitCode{};
				m_process->handle().wait(nativeExitCode, ec);
				m_returnCode = ec ? 0 : boost::process::evaluate_exit_code(nativeExitCode);

				if (m_stdoutThread) m_stdoutThread->join();
				if (m_stderrThread) m_stderrThread->join();
				m_processObserver->onFinish(m_returnCode, getError());
			}

			static void readPipeLines(const std::shared_ptr<boost::asio::readable_pipe>& pipe,
										 const std::function<void(const std::string&)>& onLine)
			{
				std::string buffer;
				char chunk[1024];
				boost::system::error_code ec;
				for (;;)
				{
					const auto bytesRead = pipe->read_some(boost::asio::buffer(chunk, sizeof(chunk)), ec);
					if (bytesRead > 0)
					{
						buffer.append(chunk, bytesRead);
						std::size_t pos = 0;
						while (true)
						{
							const auto newlinePos = buffer.find('\n', pos);
							if (newlinePos == std::string::npos)
								break;
							auto lineLen = newlinePos - pos;
							if (lineLen > 0 && buffer[pos + lineLen - 1] == '\r')
								--lineLen;
							onLine(buffer.substr(pos, lineLen));
							pos = newlinePos + 1;
						}
						if (pos > 0)
							buffer.erase(0, pos);
					}
					if (ec)
						break;
				}
				if (!buffer.empty())
				{
					if (buffer.back() == '\r')
						buffer.pop_back();
					onLine(buffer);
				}
			}

			static void stdOutRedirectWorker(std::shared_ptr<boost::asio::readable_pipe> pipe,
														boost::shared_ptr<IExternalProcessLogger> logger)
			{
				logger->init();
				logger->information("#### START ####");
				readPipeLines(pipe, [&logger](const std::string& line)
				{
					logger->information(line);
				});
			}

			static void stdErrRedirectWorker(std::shared_ptr<boost::asio::readable_pipe> pipe,
														boost::shared_ptr<IExternalProcessLogger> logger,
														boost::shared_ptr<std::string> lastError)
			{
				logger->init();
				readPipeLines(pipe, [&logger, &lastError](const std::string& line)
				{
					*lastError += line;
					logger->error(line);
				});
			}

			boost::shared_ptr<ICommandLine> m_commandLine;
			boost::shared_ptr<IProcessObserver> m_processObserver;
			boost::asio::io_context m_ioContext;
			std::unique_ptr<boost::process::process> m_process;
			mutable boost::recursive_mutex m_processMutex;
			boost::shared_ptr<boost::thread> m_processMonitorThread;
			boost::shared_ptr<boost::thread> m_stdoutThread;
			boost::shared_ptr<boost::thread> m_stderrThread;
			int m_returnCode;
			boost::shared_ptr<std::string> m_lastError;
		};

		CProcess::CProcess(boost::shared_ptr<ICommandLine> commandLine,
								 boost::shared_ptr<IProcessObserver> processObserver,
								 boost::shared_ptr<IExternalProcessLogger> logger)
			: m_impl(std::make_unique<CProcessImpl>(std::move(commandLine), std::move(processObserver), std::move(logger)))
		{
		}

		CProcess::~CProcess() = default;
		void CProcess::kill() { m_impl->kill(); }
		int CProcess::getReturnCode() const { return m_impl->getReturnCode(); }
		std::string CProcess::getError() const { return m_impl->getError(); }
	}
} // namespace shared::process
