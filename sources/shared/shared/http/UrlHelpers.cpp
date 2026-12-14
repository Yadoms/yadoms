#include "stdafx.h"
#include "UrlHelpers.h"
#include <regex>

using namespace shared::http;

void CUrlHelpers::appendPath(std::string& url,
                             const std::string& pathToAppend)
{
   if (!boost::iends_with(url, "/"))
      url += "/";
   url += pathToAppend;
}

std::string CUrlHelpers::getFileName(const std::string& url)
{
   // RFC 3986 Appendix B URI regex: group 5 is the path component
   static const std::regex UriRegex(
      R"(^(([^:/?#]+):)?(//([^/?#]*))?([^?#]*)(\?([^#]*))?(#(.*))?$)"
   );
   std::smatch match;
   if (!std::regex_match(url, match, UriRegex))
      return {};

   const std::string path = match[5].str();
   const auto end = path.find_last_not_of('/');
   if (end == std::string::npos)
      return {};

   const auto start = path.find_last_of('/', end);
   const auto maybeFile = (start == std::string::npos)
                             ? path.substr(0, end + 1)
                             : path.substr(start + 1, end - start);

   if (maybeFile.find('.') != std::string::npos)
      return maybeFile;  // NOLINT(clang-diagnostic-nrvo, performance-no-automatic-move)

   return {};
}

bool CUrlHelpers::isValidUri(const std::string& uri)
{
   static const std::regex UriPattern(
      R"(^([A-Za-z][A-Za-z0-9+\-.]*:)?(//([A-Za-z0-9\-._~!$&'()*+,;=:@]|%[0-9A-Fa-f]{2})*(:[0-9]*)?)?([A-Za-z0-9\-._~!$&'()*+,;=:@/]|%[0-9A-Fa-f]{2})*(\?([A-Za-z0-9\-._~!$&'()*+,;=:@/?]|%[0-9A-Fa-f]{2})*)?(#([A-Za-z0-9\-._~!$&'()*+,;=:@/?]|%[0-9A-Fa-f]{2})*)?$)"
   );
   return std::regex_match(uri, UriPattern);
}
