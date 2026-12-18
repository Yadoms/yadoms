#include "stdafx.h"
#include "IPX800Configuration.h"
#include <boost/lexical_cast.hpp>
#include <shared/encryption/Xor.h>

CIPX800Configuration::CIPX800Configuration()
   : m_data(shared::CDataContainer::make())
{}

CIPX800Configuration::~CIPX800Configuration()
{}

void CIPX800Configuration::initializeWith(const boost::shared_ptr<shared::CDataContainer>& data)
{
   m_data->initializeWith(data);
}

std::string CIPX800Configuration::getIPAddressWithSocket() const
{
   const auto ip = m_data->get<std::string>("IPAddress");
   const auto port = m_data->get<std::string>("Port");
   return (ip.find(':') != std::string::npos ? "[" + ip + "]" : ip) + ":" + port;
}

bool CIPX800Configuration::isPasswordActivated() const
{
   return m_data->get<bool>("authentication.checkbox");
}

std::string CIPX800Configuration::getPassword() const
{
   return shared::encryption::CXor::decryptBase64(m_data->get<std::string>("authentication.content.Password"));
}