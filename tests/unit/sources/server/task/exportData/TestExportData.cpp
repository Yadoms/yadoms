#include "stdafx.h"
#include <boost/test/unit_test.hpp>

#include <task/exportData/ExportData.h>
#include <shared/compression/Extract.h>

#include <fstream>

namespace
{
   class CTemporaryDirectory
   {
   public:
	  CTemporaryDirectory()
		 : m_path(boost::filesystem::temp_directory_path() /
				  boost::filesystem::unique_path("yadoms-export-data-test-%%%%-%%%%"))
	  {
		 boost::filesystem::create_directories(m_path);
	  }

	  ~CTemporaryDirectory()
	  {
		 boost::system::error_code error;
		 boost::filesystem::remove_all(m_path, error);
	  }

	  const boost::filesystem::path& path() const
	  {
		 return m_path;
	  }

   private:
	  boost::filesystem::path m_path;
   };

   class CTestPathProvider final : public IPathProvider
   {
   public:
	  explicit CTestPathProvider(boost::filesystem::path backupPath)
		 : m_backupPath(std::move(backupPath))
	  {
	  }

	  const boost::filesystem::path& logsPath() const override { return m_emptyPath; }
	  const boost::filesystem::path& webServerPath() const override { return m_emptyPath; }
	  const boost::filesystem::path& widgetsPath() const override { return m_emptyPath; }
	  const boost::filesystem::path& pluginsPath() const override { return m_emptyPath; }
	  const boost::filesystem::path& pluginsLogPath() const override { return m_emptyPath; }
	  const boost::filesystem::path& pluginsDataPath() const override { return m_emptyPath; }
	  const boost::filesystem::path& scriptsPath() const override { return m_emptyPath; }
	  const boost::filesystem::path& scriptsLogPath() const override { return m_emptyPath; }
	  const boost::filesystem::path& scriptInterpretersPath() const override { return m_emptyPath; }
	  const boost::filesystem::path& scriptInterpretersLogPath() const override { return m_emptyPath; }
	  const boost::filesystem::path& databaseSqliteFile() const override { return m_emptyPath; }
	  const boost::filesystem::path& backupPath() const override { return m_backupPath; }

   private:
	  boost::filesystem::path m_emptyPath;
	  boost::filesystem::path m_backupPath;
   };

   class CTestExportDataHandler final : public task::exportData::IExportDataHandler
   {
   public:
	  explicit CTestExportDataHandler(bool& collected)
		 : m_collected(collected)
	  {
	  }

	  std::string taskName() const override { return "exportDataTest"; }
	  std::string i18nLabel() const override { return "Export data test"; }
	  int maxTries() override { return 1; }
	  bool checkEnoughSpace(const boost::filesystem::path&) override { return true; }

	  void collectDataTo(const boost::filesystem::path& tempFolder,
						 std::function<void(int)> onProgressionPercentFct) override
	  {
		 boost::filesystem::create_directories(tempFolder / "nested");
		 std::ofstream output((tempFolder / "nested" / "payload.txt").string(), std::ios::binary);
		 output << "export payload";
		 output.close();
		 m_collected = output.good();
		 onProgressionPercentFct(100);
	  }

   private:
	  bool& m_collected;
   };
}

BOOST_AUTO_TEST_SUITE(TestExportData)

BOOST_AUTO_TEST_CASE(ExportsCollectedFilesToZipAndReportsCompletion)
{
   CTemporaryDirectory tempDirectory;
   const auto backupPath = tempDirectory.path() / "backups";
   bool collected = false;
   task::exportData::CExportData exportData(
	  boost::make_shared<CTestPathProvider>(backupPath),
	  std::make_unique<CTestExportDataHandler>(collected));

   std::vector<float> progress;
   exportData.doWork([&progress](bool active,
								 boost::optional<float> percentage,
								 std::string,
								 std::string,
								 boost::shared_ptr<shared::CDataContainer>)
   {
	  BOOST_REQUIRE(active);
	  BOOST_REQUIRE(percentage);
	  progress.push_back(*percentage);
   });

   BOOST_REQUIRE(collected);
   BOOST_REQUIRE(boost::filesystem::exists(backupPath));

   std::vector<boost::filesystem::path> archives;
   for (const auto& entry : boost::filesystem::directory_iterator(backupPath))
   {
	  if (entry.path().extension() == ".zip")
		 archives.push_back(entry.path());
	  BOOST_CHECK(entry.path().extension() != ".inprogress");
   }
   BOOST_REQUIRE_EQUAL(archives.size(), 1u);

   shared::compression::CExtract extractor;
   const auto extractedPath = tempDirectory.path() / "extracted";
   extractor.to(archives.front(), extractedPath);

   boost::filesystem::path extractedPayload;
   for (const auto& entry : boost::filesystem::recursive_directory_iterator(extractedPath))
   {
	  if (entry.path().filename() == "payload.txt")
		 extractedPayload = entry.path();
   }
   BOOST_REQUIRE(!extractedPayload.empty());

   std::ifstream input(extractedPayload.string(), std::ios::binary);
   const std::string contents((std::istreambuf_iterator<char>(input)), std::istreambuf_iterator<char>());
   BOOST_CHECK_EQUAL(contents, "export payload");
   BOOST_CHECK(!progress.empty());
   BOOST_CHECK_EQUAL(progress.back(), 100.0f);
}

BOOST_AUTO_TEST_SUITE_END()
