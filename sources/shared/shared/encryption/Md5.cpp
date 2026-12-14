#include "stdafx.h"
#include "Md5.h"
#include <array>
#include <memory>
#include <vector>
#include <openssl/evp.h>
#include <shared/exception/Exception.hpp>

namespace shared
{
   namespace encryption
   {
      namespace
      {
         std::string toHex(const unsigned char* digest, unsigned int len)
         {
            static constexpr char hexDigits[] = "0123456789abcdef";
            std::string result;
            result.reserve(len * 2);
            for (unsigned int i = 0; i < len; ++i)
            {
               result.push_back(hexDigits[(digest[i] >> 4) & 0x0F]);
               result.push_back(hexDigits[digest[i] & 0x0F]);
            }
            return result;
         }

         std::unique_ptr<EVP_MD_CTX, decltype(&EVP_MD_CTX_free)> createMd5Context()
         {
            std::unique_ptr<EVP_MD_CTX, decltype(&EVP_MD_CTX_free)> ctx(EVP_MD_CTX_new(), &EVP_MD_CTX_free);
            if (!ctx)
               throw exception::CException("Failed to allocate EVP_MD_CTX");
            if (EVP_DigestInit_ex(ctx.get(), EVP_md5(), nullptr) != 1)
               throw exception::CException("Failed to initialize MD5 digest");
            return ctx;
         }

         std::string finalizeMd5(EVP_MD_CTX* ctx)
         {
            std::array<unsigned char, EVP_MAX_MD_SIZE> digest{};
            unsigned int digestLen = 0;
            if (EVP_DigestFinal_ex(ctx, digest.data(), &digestLen) != 1)
               throw exception::CException("Failed to finalize MD5 digest");
            return toHex(digest.data(), digestLen);
         }
      } // namespace

      std::string CMd5::digest(const std::string& data)
      {
         const auto ctx = createMd5Context();
         if (!data.empty() && EVP_DigestUpdate(ctx.get(), data.data(), data.size()) != 1)
            throw exception::CException("Failed to update MD5 digest");
         return finalizeMd5(ctx.get());
      }

      std::string CMd5::digestFile(const std::string& file)
      {
         std::ifstream ifHash(file.c_str(), std::ios::binary);
         if (!ifHash.is_open())
            throw exception::CException("File not found: " + file);

         const auto ctx = createMd5Context();
         constexpr size_t bufSize = 0x100000;
         std::vector<char> buf(bufSize);

         while (ifHash)
         {
            ifHash.read(buf.data(), static_cast<std::streamsize>(buf.size()));
            const auto bytesRead = ifHash.gcount();
            if (bytesRead > 0)
            {
               if (EVP_DigestUpdate(ctx.get(), buf.data(), static_cast<size_t>(bytesRead)) != 1)
                  throw exception::CException("Failed to update MD5 digest");
            }
         }

         if (ifHash.bad() || !ifHash.eof())
            throw exception::CException("Failed to read file: " + file);

         return finalizeMd5(ctx.get());
      }
   } // namespace encryption
} // namespace shared
