#include "stdafx.h"
#include "HttpMethods.h"
#include <curlpp/Easy.hpp>
#include <curlpp/Infos.hpp>
#include <curlpp/Options.hpp>
#include <shared/exception/Exception.hpp>
#include <shared/Log.h>
#include <shared/http/curlppHelpers.h>
#include <boost/algorithm/string.hpp>
#include <boost/property_tree/ptree.hpp>
#include <boost/property_tree/xml_parser.hpp>
#include <cstdint>

namespace http
{
   boost::posix_time::time_duration CHttpMethods::httpRequestDefaultTimeout(boost::posix_time::time_duration(boost::posix_time::seconds(45)));

   bool CHttpMethods::SendGetRequest(
      const std::string& url,
      const boost::shared_ptr<shared::CDataContainer>& credentials,
      const boost::shared_ptr<shared::CDataContainer>& parameters,
      boost::function1<void, boost::shared_ptr<shared::CDataContainer>&> onReceive,
      http::httpContext& context,
      const boost::posix_time::time_duration& timeout)
   {
      const auto requestUrl = url + shared::http::CCurlppHelpers::stringifyParameters(parameters->getAsMap<std::string>());
      std::string body;
      std::string responseHeaders;

      const auto performRequest = [&](const bool useCredentials)
      {
         body.clear();
         responseHeaders.clear();
         curlpp::Easy request;
         request.setOpt<curlpp::options::Url>(requestUrl);
         request.setOpt<curlpp::options::Timeout>(static_cast<long>(std::max<int64_t>(1, timeout.total_seconds())));
         shared::http::CCurlppHelpers::setProxy(request, requestUrl);
         request.setOpt<curlpp::options::WriteFunction>([&body](char* data, const size_t size, const size_t count)
         {
            const auto bytes = size * count;
            body.append(data, bytes);
            return bytes;
         });
         request.setOpt<curlpp::options::HeaderFunction>([&responseHeaders](char* data, const size_t size, const size_t count)
         {
            const auto bytes = size * count;
            responseHeaders.append(data, bytes);
            return bytes;
         });

         if (useCredentials)
         {
            const auto username = credentials->get<std::string>("user");
            const auto password = credentials->get<std::string>("password");
            request.setOpt<curlpp::options::HttpAuth>(CURLAUTH_BASIC);
            request.setOpt<curlpp::options::UserPwd>(username + ":" + password);
         }

         try
         {
            request.perform();
         }
         catch (const curlpp::LibcurlRuntimeError& error)
         {
            throw shared::exception::CException(std::string("Fail to send GET request: ") + error.what());
         }
         return curlpp::infos::ResponseCode::get(request);
      };

      auto statusCode = performRequest(context.basicCredential());
      if (statusCode == 401 && !context.basicCredential())
      {
         context.setBasicCredential(true);
         statusCode = performRequest(true);
      }

      if (statusCode == 200)
      {
         std::string contentType;
         std::istringstream headers(responseHeaders);
         std::string header;
         while (std::getline(headers, header))
         {
            if (boost::istarts_with(header, "Content-Type:"))
            {
               contentType = header.substr(header.find(':') + 1);
               boost::trim(contentType);
               break;
            }
         }

         std::istringstream responseBody(body);
         auto treeResponse = shared::CDataContainer::make();
         if (XmlResponseReader(responseBody, contentType, treeResponse))
         {
            onReceive(treeResponse);
            return true;
         }

         const auto message = (boost::format("content not yet managed : %1%") % contentType).str();
         YADOMS_LOG(error) << message;
         throw shared::exception::CException(message);
      }
      if (statusCode == 401)
      {
         YADOMS_LOG(error) << "HTTP : unauthorized access";
         throw shared::exception::CException("HTTP : unauthorized access");
      }

      const auto message = (boost::format("Invalid HTTP result : %1%") % statusCode).str();
      YADOMS_LOG(error) << message;
      throw shared::exception::CException(message);
   }

   boost::shared_ptr<shared::CDataContainer> CHttpMethods::SendGetRequest(
      const std::string& url,
      const boost::shared_ptr<shared::CDataContainer>& parameters,
      http::httpContext& context,
      const boost::posix_time::time_duration& timeout)
   {
      boost::shared_ptr<shared::CDataContainer> responseData = shared::CDataContainer::make();
      boost::shared_ptr<shared::CDataContainer> credentials = shared::CDataContainer::make();

      SendGetRequest(
         url,
         credentials,
         parameters,
         [&](const boost::shared_ptr<shared::CDataContainer>& data)
         {
            responseData = data;
         },
         context,
            timeout);

      return responseData;
   }

   boost::shared_ptr<shared::CDataContainer> CHttpMethods::SendGetRequest(
      const std::string& url,
      const boost::shared_ptr<shared::CDataContainer>& credentials,
      const boost::shared_ptr<shared::CDataContainer>& parameters,
      http::httpContext& context,
      const boost::posix_time::time_duration& timeout)
   {
      boost::shared_ptr<shared::CDataContainer> responseData = shared::CDataContainer::make();

      SendGetRequest(
         url,
         credentials,
         parameters,
         [&](const boost::shared_ptr<shared::CDataContainer>& data)
         {
            responseData = data;
         },
         context,
            timeout);

      return responseData;
   }

   //keep this method out of class scope, to avoid including boot/property_tree headers
   void parseNode(boost::shared_ptr<shared::CDataContainer>& container, boost::property_tree::ptree node)
   {
      boost::property_tree::ptree::const_iterator end = node.end();
      std::string attributeName;
      std::string attributeValue;

      for (boost::property_tree::ptree::const_iterator it = node.begin(); it != end; ++it)
      {
         if (it->second.size() != 0)
         {
            parseNode(container, it->second);
         }
         else
         {
            if (it->first == "id" || it->first == "var")
               attributeName = it->second.data();

            if (it->first == "value")
               attributeValue = it->second.data();
         }
      }

      container->set(attributeName, attributeValue);
   }

   bool CHttpMethods::XmlResponseReader(std::istream& stream,
      const std::string& contentType,
      boost::shared_ptr<shared::CDataContainer>& treeResponse)
   {
      if (boost::icontains(contentType, "text/xml"))
      {
         //use boostptree
         boost::property_tree::ptree local;
         boost::property_tree::xml_parser::read_xml(stream, local);
         parseNode(treeResponse, local);

         //request content may be empty
         return true;
      }

      return false;
   }
} // namespace http