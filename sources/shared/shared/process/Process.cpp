#include "stdafx.h"
#include "Process.h"
#include <Poco/Process.h>
#include <Poco/PipeStream.h>
#include <Poco/Exception.h>
#include <chrono>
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
					if (m_processHandle && Poco::Process::isRunning(*m_processHandle))
					{
						Poco::Process::kill(*m_processHandle);
						const auto timeout = std::chrono::steady_clock::now() + std::chrono::seconds(10);
						while (m_processHandle->tryWait() == -1)
						{
							if (std::chrono::steady_clock::now() > timeout)
							{
								YADOMS_LOG(error) << "Process " << m_commandLine->executable() << " (pid " << m_processHandle->id()
														<< ") doesn't end after kill";
								return;
							}
							std::this_thread::sleep_for(std::chrono::milliseconds(100));
						}
					}
				}
				catch (Poco::NotFoundException&) {}
				catch (Poco::RuntimeException&) {}

				if (m_processMonitorThread)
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
					Poco::Process::Args args(m_commandLine->args().begin(), m_commandLine->args().end());
					YADOMS_LOG(debug) << "Start process " << m_commandLine->executable() << " from " << m_commandLine->workingDirectory();

					Poco::Pipe outPipe, errPipe;
#if defined(WIN32) || defined(_WIN32)
					// Inherit CTRL+C ignore flag in child processes so Ctrl-C in Yadoms console
					// doesn't abruptly terminate plugins with 0xC000013A before clean IPC shutdown.
					struct CScopedIgnoreCtrlC
					{
						CScopedIgnoreCtrlC() { SetConsoleCtrlHandler(nullptr, TRUE); }
						~CScopedIgnoreCtrlC() { SetConsoleCtrlHandler(nullptr, FALSE); }
					} ignoreCtrlCGuard;
#endif
					m_processHandle = boost::make_shared<Poco::ProcessHandle>(
						Poco::Process::launch(m_commandLine->executable().string(), args,
													 m_commandLine->workingDirectory().string(), nullptr,
													 logger ? &outPipe : nullptr, logger ? &errPipe : nullptr));

					if (logger)
					{
						auto moduleStdOut = boost::make_shared<Poco::PipeInputStream>(outPipe);
						auto moduleStdErr = boost::make_shared<Poco::PipeInputStream>(errPipe);
						m_stdoutThread = boost::make_shared<boost::thread>(stdOutRedirectWorker, moduleStdOut, logger);
						m_stderrThread = boost::make_shared<boost::thread>(stdErrRedirectWorker, moduleStdErr, logger, m_lastError);
					}
					if (m_processObserver)
						m_processMonitorThread = boost::make_shared<boost::thread>(&CProcessImpl::monitorThreaded, this);
				}
				catch (Poco::Exception& ex)
				{
					throw std::runtime_error(std::string("Unable to start process, ") + ex.what());
				}
			}

			void monitorThreaded()
			{
				m_processMutex.lock();
				const auto processHandle = *m_processHandle;
				m_processMutex.unlock();

				m_processObserver->onStart();
				if (!Poco::Process::isRunning(processHandle))
					m_returnCode = 0;
				else
				{
					try { m_returnCode = Poco::Process::wait(processHandle); }
					catch (Poco::SystemException&) { m_returnCode = 0; }
				}

				if (m_stdoutThread) m_stdoutThread->join();
				if (m_stderrThread) m_stderrThread->join();
				m_processObserver->onFinish(m_returnCode, getError());
			}

			static void stdOutRedirectWorker(boost::shared_ptr<Poco::PipeInputStream> stream,
														boost::shared_ptr<IExternalProcessLogger> logger)
			{
				logger->init();
				logger->information("#### START ####");
				char line[1024];
				while (stream->getline(line, sizeof line)) logger->information(line);
			}

			static void stdErrRedirectWorker(boost::shared_ptr<Poco::PipeInputStream> stream,
														boost::shared_ptr<IExternalProcessLogger> logger,
														boost::shared_ptr<std::string> lastError)
			{
				logger->init();
				char line[1024];
				while (stream->getline(line, sizeof line))
				{
					*lastError += line;
					logger->error(line);
				}
			}

			boost::shared_ptr<ICommandLine> m_commandLine;
			boost::shared_ptr<IProcessObserver> m_processObserver;
			boost::shared_ptr<Poco::ProcessHandle> m_processHandle;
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
