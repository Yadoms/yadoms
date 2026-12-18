#pragma once

#include <cstdint>
#include <fstream>
#include <limits>
#include <stdexcept>
#include <string>
#include <vector>

namespace test_common
{
   namespace zipArchive
   {
	  inline void appendUInt16(std::vector<unsigned char>& output, std::uint16_t value)
	  {
		 output.push_back(static_cast<unsigned char>(value & 0xFF));
		 output.push_back(static_cast<unsigned char>((value >> 8) & 0xFF));
	  }

	  inline void appendUInt32(std::vector<unsigned char>& output, std::uint32_t value)
	  {
		 output.push_back(static_cast<unsigned char>(value & 0xFF));
		 output.push_back(static_cast<unsigned char>((value >> 8) & 0xFF));
		 output.push_back(static_cast<unsigned char>((value >> 16) & 0xFF));
		 output.push_back(static_cast<unsigned char>((value >> 24) & 0xFF));
	  }

	  inline std::uint32_t crc32(const std::string& data)
	  {
		 std::uint32_t crc = 0xFFFFFFFF;
		 for (const auto character : data)
		 {
			crc ^= static_cast<unsigned char>(character);
			for (int bit = 0; bit < 8; ++bit)
			   crc = (crc >> 1) ^ (0xEDB88320 & (0 - (crc & 1)));
		 }
		 return ~crc;
	  }
   }

   inline void createStoredZipArchive(const std::string& archivePath,
									  const std::string& entryName,
									  const std::string& contents)
   {
	  if (entryName.size() > std::numeric_limits<std::uint16_t>::max() ||
		  contents.size() > std::numeric_limits<std::uint32_t>::max())
		 throw std::length_error("ZIP test entry exceeds the classic ZIP format limits");

	  const auto nameLength = static_cast<std::uint16_t>(entryName.size());
	  const auto contentLength = static_cast<std::uint32_t>(contents.size());
	  const auto checksum = zipArchive::crc32(contents);

	  std::vector<unsigned char> localHeader;
	  zipArchive::appendUInt32(localHeader, 0x04034B50);
	  zipArchive::appendUInt16(localHeader, 20);
	  zipArchive::appendUInt16(localHeader, 0);
	  zipArchive::appendUInt16(localHeader, 0);
	  zipArchive::appendUInt16(localHeader, 0);
	  zipArchive::appendUInt16(localHeader, 0);
	  zipArchive::appendUInt32(localHeader, checksum);
	  zipArchive::appendUInt32(localHeader, contentLength);
	  zipArchive::appendUInt32(localHeader, contentLength);
	  zipArchive::appendUInt16(localHeader, nameLength);
	  zipArchive::appendUInt16(localHeader, 0);
	  localHeader.insert(localHeader.end(), entryName.begin(), entryName.end());
	  localHeader.insert(localHeader.end(), contents.begin(), contents.end());

	  std::vector<unsigned char> centralDirectory;
	  zipArchive::appendUInt32(centralDirectory, 0x02014B50);
	  zipArchive::appendUInt16(centralDirectory, 20);
	  zipArchive::appendUInt16(centralDirectory, 20);
	  zipArchive::appendUInt16(centralDirectory, 0);
	  zipArchive::appendUInt16(centralDirectory, 0);
	  zipArchive::appendUInt16(centralDirectory, 0);
	  zipArchive::appendUInt16(centralDirectory, 0);
	  zipArchive::appendUInt32(centralDirectory, checksum);
	  zipArchive::appendUInt32(centralDirectory, contentLength);
	  zipArchive::appendUInt32(centralDirectory, contentLength);
	  zipArchive::appendUInt16(centralDirectory, nameLength);
	  zipArchive::appendUInt16(centralDirectory, 0);
	  zipArchive::appendUInt16(centralDirectory, 0);
	  zipArchive::appendUInt16(centralDirectory, 0);
	  zipArchive::appendUInt16(centralDirectory, 0);
	  zipArchive::appendUInt32(centralDirectory, 0);
	  zipArchive::appendUInt32(centralDirectory, 0);
	  centralDirectory.insert(centralDirectory.end(), entryName.begin(), entryName.end());

	  std::vector<unsigned char> endOfCentralDirectory;
	  zipArchive::appendUInt32(endOfCentralDirectory, 0x06054B50);
	  zipArchive::appendUInt16(endOfCentralDirectory, 0);
	  zipArchive::appendUInt16(endOfCentralDirectory, 0);
	  zipArchive::appendUInt16(endOfCentralDirectory, 1);
	  zipArchive::appendUInt16(endOfCentralDirectory, 1);
	  zipArchive::appendUInt32(endOfCentralDirectory, static_cast<std::uint32_t>(centralDirectory.size()));
	  zipArchive::appendUInt32(endOfCentralDirectory, static_cast<std::uint32_t>(localHeader.size()));
	  zipArchive::appendUInt16(endOfCentralDirectory, 0);

	  std::ofstream output(archivePath, std::ios::binary);
	  output.write(reinterpret_cast<const char*>(localHeader.data()), static_cast<std::streamsize>(localHeader.size()));
	  output.write(reinterpret_cast<const char*>(centralDirectory.data()), static_cast<std::streamsize>(centralDirectory.size()));
	  output.write(reinterpret_cast<const char*>(endOfCentralDirectory.data()), static_cast<std::streamsize>(endOfCentralDirectory.size()));
	  output.close();
	  if (!output)
		 throw std::runtime_error("Failed to write ZIP test archive");
   }
}
