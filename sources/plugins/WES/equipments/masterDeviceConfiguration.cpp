#include "stdafx.h"
#include "masterDeviceConfiguration.h"
#include <boost/lexical_cast.hpp>
#include <shared/encryption/Xor.h>

CmasterDeviceConfiguration::CmasterDeviceConfiguration()
   :m_data(shared::CDataContainer::make())
{}

CmasterDeviceConfiguration::~CmasterDeviceConfiguration()
{}

void CmasterDeviceConfiguration::initializeWith(const boost::shared_ptr<shared::CDataContainer>& data)
{
   m_data->initializeWith(data);
}

std::string CmasterDeviceConfiguration::getIPAddressWithSocket() const
{
   const auto ip = m_data->get<std::string>("IPAddress");
   const auto port = m_data->get<std::string>("Port");
   return (ip.find(':') != std::string::npos ? "[" + ip + "]" : ip) + ":" + port;
}

std::string CmasterDeviceConfiguration::getPassword() const
{
   return shared::encryption::CXor::decryptBase64(m_data->get<std::string>("authentication.content.Password"));
}

bool CmasterDeviceConfiguration::credentialActivated() const {
	return m_data->getWithDefault<bool>("authentication.checkbox", true);
}

std::string CmasterDeviceConfiguration::getUser() const
{
   return m_data->get<std::string>("authentication.content.User");
}

bool CmasterDeviceConfiguration::isAnalogInputsActivated() const{
	return m_data->exists("analog");
}

std::string CmasterDeviceConfiguration::analogInputsType(int index) const{
   return m_data->get<std::string>("analog.content.ana" + boost::lexical_cast<std::string>(index));
}