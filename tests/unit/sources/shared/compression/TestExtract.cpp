#include "stdafx.h"
#include <boost/test/unit_test.hpp>

#include <shared/compression/Extract.h>
#include <shared/exception/NotSupported.hpp>
#include <shared/tools/Random.h>
#include <testCommon/zipArchive.h>

#include <fstream>

namespace
{
   class CTemporaryDirectory
   {
   public:
	  CTemporaryDirectory()
		 : m_path(std::filesystem::temp_directory_path() /
				  ("yadoms-extract-test-" + shared::tools::CRandom::generateUUID()))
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

   std::filesystem::path createArchive(const std::filesystem::path& archive)
   {
	  test_common::createStoredZipArchive(archive.string(), "nested/payload.txt", "archive payload");
	  return archive;
   }

   std::filesystem::path findPayload(const std::filesystem::path& directory)
   {
	  for (const auto& entry : std::filesystem::recursive_directory_iterator(directory))
	  {
		 if (entry.path().filename() == "payload.txt")
			return entry.path();
	  }
	  return {};
   }

   std::string readFile(const std::filesystem::path& file)
   {
	  std::ifstream input(file.string(), std::ios::binary);
	  return std::string(std::istreambuf_iterator<char>(input), std::istreambuf_iterator<char>());
   }
}

BOOST_AUTO_TEST_SUITE(TestExtract)

BOOST_AUTO_TEST_CASE(ExtractsArchiveToRequestedDirectory)
{
   CTemporaryDirectory tempDirectory;
   const auto archive = createArchive(tempDirectory.path() / "package.zip");
   const auto extractionPath = tempDirectory.path() / "output";

   shared::compression::CExtract extractor;
   BOOST_CHECK(extractor.to(archive, extractionPath) == extractionPath);
   const auto payload = findPayload(extractionPath);
   BOOST_REQUIRE(!payload.empty());
   BOOST_CHECK_EQUAL(readFile(payload), "archive payload");
}

BOOST_AUTO_TEST_CASE(ExtractsArchiveBesideItWhenUsingHere)
{
   CTemporaryDirectory tempDirectory;
   const auto packageDirectory = tempDirectory.path() / "packages";
   std::filesystem::create_directories(packageDirectory);
   const auto archive = createArchive(packageDirectory / "release.zip");

   shared::compression::CExtract extractor;
   const auto extractedPath = extractor.here(archive);

   BOOST_CHECK(extractedPath == packageDirectory / "release");
   const auto payload = findPayload(extractedPath);
   BOOST_REQUIRE(!payload.empty());
   BOOST_CHECK_EQUAL(readFile(payload), "archive payload");
}

BOOST_AUTO_TEST_CASE(RejectsUnsupportedExtension)
{
   CTemporaryDirectory tempDirectory;
   const auto archive = tempDirectory.path() / "package.txt";
   std::ofstream(archive.string()) << "not an archive";

   shared::compression::CExtract extractor;
   BOOST_CHECK_THROW(extractor.to(archive, tempDirectory.path() / "output"), shared::exception::CNotSupported);
}

BOOST_AUTO_TEST_CASE(ReportsExtractionFailure)
{
   CTemporaryDirectory tempDirectory;
   const auto archive = createArchive(tempDirectory.path() / "package.zip");
   const auto extractionPath = tempDirectory.path() / "output";
   std::ofstream(extractionPath.string()) << "not a directory";

   shared::compression::CExtract extractor;
   BOOST_CHECK_THROW(extractor.to(archive, extractionPath), std::exception);
}

BOOST_AUTO_TEST_SUITE_END()
