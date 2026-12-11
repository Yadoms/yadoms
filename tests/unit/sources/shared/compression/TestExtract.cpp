#include "stdafx.h"
#include <boost/test/unit_test.hpp>

#include <shared/compression/Extract.h>
#include <shared/exception/NotSupported.hpp>
#include <testCommon/zipArchive.h>

#include <fstream>

namespace
{
   class CTemporaryDirectory
   {
   public:
	  CTemporaryDirectory()
		 : m_path(boost::filesystem::temp_directory_path() /
				  boost::filesystem::unique_path("yadoms-extract-test-%%%%-%%%%"))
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

   boost::filesystem::path createArchive(const boost::filesystem::path& archive)
   {
	  test_common::createStoredZipArchive(archive.string(), "nested/payload.txt", "archive payload");
	  return archive;
   }

   boost::filesystem::path findPayload(const boost::filesystem::path& directory)
   {
	  for (const auto& entry : boost::filesystem::recursive_directory_iterator(directory))
	  {
		 if (entry.path().filename() == "payload.txt")
			return entry.path();
	  }
	  return {};
   }

   std::string readFile(const boost::filesystem::path& file)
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
   boost::filesystem::create_directories(packageDirectory);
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
