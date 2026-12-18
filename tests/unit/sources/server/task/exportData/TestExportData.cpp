#include "stdafx.h"
#include <boost/test/unit_test.hpp>

#include <task/exportData/ExportData.h>
#include <shared/compression/Extract.h>
#include <shared/tools/Random.h>

#include <fstream>

namespace
{
   class CTemporaryDirectory
   {
   public:
	  CTemporaryDirectory()
		 : m_path(std::filesystem::temp_directory_path() /
				  ("yadoms-export-data-test-" + shared::tools::CRandom::generateUUID()))
	  {
		 std::filesystem::create_directories(m_path);
	  }

	  ~CTemporaryDirectory()
	  {
		 std::error_code error;
		 std::filesystem::remove_all(m_path, error);
	  }

	  const std::filesystem::path& path() const
	  {
		 return m_path;
	  }

   private:
	  std::filesystem::path m_path;
   };

   class CTestPathProvider final : public IPathProvider
   {
   public:
	  explicit CTestPathProvider(std::filesystem::path backupPath)
		 : m_backupPath(std::move(backupPath))
	  {
	  }

	  const std::filesystem::path& logsPath() const override { return m_emptyPath; }
	  const std::filesystem::path& webServerPath() const override { return m_emptyPath; }
	  const std::filesystem::path& widgetsPath() const override { return m_emptyPath; }
	  const std::filesystem::path& pluginsPath() const override { return m_emptyPath; }
	  const std::filesystem::path& pluginsLogPath() const override { return m_emptyPath; }
	  const std::filesystem::path& pluginsDataPath() const override { return m_emptyPath; }
	  const std::filesystem::path& scriptsPath() const override { return m_emptyPath; }
	  const std::filesystem::path& scriptsLogPath() const override { return m_emptyPath; }
	  const std::filesystem::path& scriptInterpretersPath() const override { return m_emptyPath; }
	  const std::filesystem::path& scriptInterpretersLogPath() const override { return m_emptyPath; }
	  const std::filesystem::path& databaseSqliteFile() const override { return m_emptyPath; }
	  const std::filesystem::path& backupPath() const override { return m_backupPath; }

   private:
	  std::filesystem::path m_emptyPath;
	  std::filesystem::path m_backupPath;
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
	  bool checkEnoughSpace(const std::filesystem::path&) override { return true; }

	  void collectDataTo(const std::filesystem::path& tempFolder,
						 std::function<void(int)> onProgressionPercentFct) override
	  {
		 std::filesystem::create_directories(tempFolder / "nested");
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
   BOOST_REQUIRE(std::filesystem::exists(backupPath));

   std::vector<std::filesystem::path> archives;
   for (const auto& entry : std::filesystem::directory_iterator(backupPath))
   {
	  if (entry.path().extension() == ".zip")
		 archives.push_back(entry.path());
	  BOOST_CHECK(entry.path().extension() != ".inprogress");
   }
   BOOST_REQUIRE_EQUAL(archives.size(), 1u);

   shared::compression::CExtract extractor;
   const auto extractedPath = tempDirectory.path() / "extracted";
   extractor.to(archives.front(), extractedPath);

   std::filesystem::path extractedPayload;
   for (const auto& entry : std::filesystem::recursive_directory_iterator(extractedPath))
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
