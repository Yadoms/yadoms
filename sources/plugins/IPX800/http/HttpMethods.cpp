#include "stdafx.h"
#include "HttpMethods.h"
#include <curlpp/Easy.hpp>
#include <curlpp/Infos.hpp>
#include <curlpp/Options.hpp>
#include <shared/http/curlppHelpers.h>
#include <shared/Log.h>

#include "failedSendingException.hpp"
#include "invalidHTTPResultException.hpp"

namespace http
{
   boost::shared_ptr<shared::CDataContainer> CHttpMethods::SendGetRequest(const std::string & url, boost::shared_ptr<shared::CDataContainer> & parameters)
   {
      try
      {
			const auto requestUrl = url + shared::http::CCurlppHelpers::stringifyParameters(parameters->getAsMap<std::string>());
			std::string responseBody;
			curlpp::Easy request;
			request.setOpt<curlpp::options::Url>(requestUrl);
			request.setOpt<curlpp::options::Timeout>(2L);
			shared::http::CCurlppHelpers::setProxy(request, requestUrl);
			request.setOpt<curlpp::options::WriteFunction>([&responseBody](char* data, const size_t size, const size_t count)
			{
				const auto bytes = size * count;
				responseBody.append(data, bytes);
				return bytes;
			});
			request.perform();

			const auto statusCode = curlpp::infos::ResponseCode::get(request);
			if (statusCode == 200)
			{

/*       The structure of this return when a command is properly executed is not JSON compliant
            {
               "product": "IPX800_V4",
               "Success"
            }

         This part add a value to this parameter, to be JSON compliant
*/       

            std::string buff = responseBody;
            size_t successFind = buff.find("Success");

            if (successFind == std::string::npos)
               return shared::CDataContainer::make(responseBody);
            else
            {
               buff.insert(successFind + 8, ": \"0\"");
               return shared::CDataContainer::make(buff);
            }
//----------------------------------------------------------------
         }
         else
         {
            auto message = (boost::format("Invalid HTTP result : %1%") % statusCode).str();
            YADOMS_LOG(error) << message ;
            throw CInvalidHTTPResultException(message);
         }
      }
      catch (const curlpp::LibcurlRuntimeError& e)
      {
         auto message = (boost::format("Fail to send get http request \"%1%\" : %2%") % url % e.what()).str();
         YADOMS_LOG(error) << message ;
         throw CFailedSendingException(message);
      }
   }
} // namespace http