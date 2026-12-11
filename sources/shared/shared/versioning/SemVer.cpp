#include "stdafx.h"
#include "SemVer.h"
#include <regex>
#include <shared/exception/Exception.hpp>

namespace shared
{
	namespace versioning
	{
		CSemVer::CSemVer()
			: m_major(0), m_minor(0), m_patch(0), m_prerelease(""), m_buildMetadata("")
		{
		}

		CSemVer::CSemVer(const std::string& stringVersion) noexcept(false)
		{
			parse(stringVersion);
		}

		CSemVer::CSemVer(int major, int minor, int patch)
			: m_major(major), m_minor(minor), m_patch(patch), m_prerelease(""), m_buildMetadata("")
		{
		}

		CSemVer::CSemVer(int major, int minor, int patch, const std::string& prerelease)
			: m_major(major), m_minor(minor), m_patch(patch), m_prerelease(prerelease), m_buildMetadata("")
		{
		}

		CSemVer::CSemVer(int major, int minor, int patch, const std::string& prerelease, const std::string& buildMetaData)
			: m_major(major), m_minor(minor), m_patch(patch), m_prerelease(prerelease), m_buildMetadata(buildMetaData)
		{
		}

		bool CSemVer::operator<(CSemVer const& rhs) const
		{
			return compare(rhs) < 0;
		}

		bool CSemVer::operator<=(CSemVer const& rhs) const
		{
			return compare(rhs) <= 0;
		}

		bool CSemVer::operator>=(CSemVer const& rhs) const
		{
			return compare(rhs) >= 0;
		}

		bool CSemVer::operator>(CSemVer const& rhs) const
		{
			return compare(rhs) > 0;
		}

		bool CSemVer::operator==(CSemVer const& rhs) const
		{
			return compare(rhs) == 0;
		}

		int CSemVer::getMajor() const
		{
			return m_major;
		}

		int CSemVer::getMinor() const
		{
			return m_minor;
		}

		int CSemVer::getPatch() const
		{
			return m_patch;
		}

		const std::string& CSemVer::getPrerelease() const
		{
			return m_prerelease;
		}

		const std::string& CSemVer::getBuildMetadata() const
		{
			return m_buildMetadata;
		}

		int CSemVer::compare(CSemVer const& rhs) const
		{
			// 0 : equal
			// 1 : this > rhs
			//-1 : this < rhs

			//Comparison (matching to SEMVER requirements)
			// compare major, minor and patch
			// if the same, the preRelease field (alphabetically ordered) make the precedence

			if (m_major > rhs.m_major)
				return 1;
			if (m_major < rhs.m_major)
				return -1;
			if (m_minor > rhs.m_minor)
				return 1;
			if (m_minor < rhs.m_minor)
				return -1;
			if (m_patch > rhs.m_patch)
				return 1;
			if (m_patch < rhs.m_patch)
				return -1;
			if (m_prerelease.empty() && rhs.m_prerelease.empty())
				return 0;
			if (m_prerelease.empty() && !rhs.m_prerelease.empty())
				return 1;
			if (!m_prerelease.empty() && rhs.m_prerelease.empty())
				return -1;
			return m_prerelease.compare(rhs.m_prerelease);
		}

		std::string CSemVer::toString() const
		{
			const auto prerelease = m_prerelease.empty() ? "" : ("-" + m_prerelease);
			const auto buildMetadata = m_buildMetadata.empty() ? "" : ("+" + m_buildMetadata);
			return std::to_string(m_major)
				+ "."
				+ std::to_string(m_minor)
				+ "."
				+ std::to_string(m_patch)
				+ prerelease
				+ buildMetadata;
		}


		void CSemVer::parse(const std::string& version) noexcept(false)
		{
			const std::regex semverPattern(
				"^[vV]?((?:0|[1-9][0-9]*))\\.((?:0|[1-9][0-9]*))\\.((?:0|[1-9][0-9]*))(?:-([0-9A-Za-z-]+(?:\\.[0-9A-Za-z-]+)*))?(?:\\+([0-9A-Za-z-]+(?:\\.[0-9A-Za-z-]+)*))?$");
			std::smatch matches;
			if (!std::regex_match(version, matches, semverPattern))
				throw exception::CException("Fail to parse version from " + version);

			try
			{
				m_major = std::stoi(matches[1].str());
				m_minor = std::stoi(matches[2].str());
				m_patch = std::stoi(matches[3].str());
				m_prerelease = matches[4].matched ? matches[4].str() : "";
				m_buildMetadata = matches[5].matched ? matches[5].str() : "";
			}
			catch (const std::exception&)
			{
				throw exception::CException("Fail to parse version from " + version);
			}
		}

		std::ostream& operator<<(std::ostream& oss, const CSemVer& rhs)
		{
			oss << rhs.toString();
			return oss;
		}
	}
} // namespace shared::versioning
