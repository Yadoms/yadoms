#include "stdafx.h"
#include <boost/test/unit_test.hpp>
#include <boost/filesystem.hpp>
#include <atomic>
#include <chrono>
#include <thread>

#include <shared/process/Process.h>
#include <shared/process/NativeExecutableCommandLine.h>
#include <shared/process/IProcessObserver.h>

namespace
{
   class CProcessObserverMock : public shared::process::IProcessObserver
   {
   public:
      void onStart() override
      {
         m_started = true;
      }

      void onFinish(int returnCode, const std::string& error) override
      {
         m_finished = true;
         m_returnCode = returnCode;
         m_error = error;
      }

      std::atomic<bool> m_started{false};
      std::atomic<bool> m_finished{false};
      std::atomic<int> m_returnCode{0};
      std::string m_error;
   };
}

BOOST_AUTO_TEST_SUITE(TestProcess)

BOOST_AUTO_TEST_CASE(ExecuteAndReportExitCode)
{
   boost::shared_ptr<CProcessObserverMock> observer = boost::make_shared<CProcessObserverMock>();
   boost::shared_ptr<shared::process::ICommandLine> commandLine;

#ifdef _WIN32
   commandLine = boost::make_shared<shared::process::CNativeExecutableCommandLine>(
      "cmd.exe", boost::filesystem::current_path(), std::vector<std::string>{"/d", "/s", "/c", "exit 7"});
#else
   commandLine = boost::make_shared<shared::process::CNativeExecutableCommandLine>(
      "/bin/sh", boost::filesystem::current_path(), std::vector<std::string>{"-c", "exit 7"});
#endif

   {
      shared::process::CProcess process(commandLine, observer, boost::shared_ptr<shared::process::IExternalProcessLogger>());
      const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(10);
      while (!observer->m_finished && std::chrono::steady_clock::now() < deadline)
         std::this_thread::sleep_for(std::chrono::milliseconds(10));

      BOOST_CHECK(observer->m_started);
      BOOST_CHECK(observer->m_finished);
      BOOST_CHECK_EQUAL(observer->m_returnCode.load(), 7);
   }
}

BOOST_AUTO_TEST_SUITE_END()
