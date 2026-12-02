#pragma once
#include "IAnswer.h"

namespace web::rest
{
   class CAcceptedAnswer final : public IAnswer
   {
   public:
      explicit CAcceptedAnswer(const std::string& resourceCreatedPath);

      CAcceptedAnswer(const CAcceptedAnswer&) = delete;
      CAcceptedAnswer(CAcceptedAnswer&&) = delete;
      CAcceptedAnswer& operator=(const CAcceptedAnswer&) = delete;
      CAcceptedAnswer& operator=(CAcceptedAnswer&&) = delete;

      ~CAcceptedAnswer() override = default;

      shared::http::ECodes code() const override;
      std::string body() const override;
      bool bodyIsFile() const override;
      EContentType contentType() const override;
      std::shared_ptr<std::map<std::string, std::string>> customHeaders() const override;

   private:
      std::shared_ptr<std::map<std::string, std::string>> _customHeaders;
   };
}
