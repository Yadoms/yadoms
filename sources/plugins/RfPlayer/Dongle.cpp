#include "stdafx.h"
#include "Dongle.h"
#include <regex>

CDongle::CDongle()
{
}
   
CDongle::~CDongle()
{
}

boost::shared_ptr<CDongle> CDongle::create(const std::string & helloCommandAnswer)
{
   boost::shared_ptr<CDongle> dongle = boost::shared_ptr<CDongle>();

   //Welcome to Ziblue Dongle RFPLAYER (RFP1000, Firmware V1.12 Mac 0xF6C09FCC)
   //Welcome to Ziblue Dongle RFPLAYER (RFP1000, Firmware=V1.14 F=433Mhz & 868Mhz EU)!
   const std::string regex1_11 = "Welcome to Ziblue Dongle (?<type>[^,\\ ]*) \\((?<model>[^,]*), Firmware[ =]V(?<firmwareVersion>\\d{1,}\\.\\d{1,})(?<fullmac> Mac (?<mac>0x[0-9A-fa-f]{8}))?\\)?(?<fullFreqs> F=(?<f433>[\\d\\.]*)Mhz & (?<f866>[\\d\\.]*)Mhz (?<mode>EU|US))?";

   const std::regex re(R"(Welcome to Ziblue Dongle ([^, ]*) \(([^,]*), Firmware[ =]V([0-9]+\.[0-9]+)( Mac (0x[0-9A-Fa-f]{8}))?\)?( F=([0-9.]*)Mhz & ([0-9.]*)Mhz (EU|US))?)");
   std::smatch match;

   if (std::regex_search(helloCommandAnswer, match, re))
   {
      dongle = boost::shared_ptr<CDongle>(new CDongle()); //dont use boost_make_shared, because ctor is private
      dongle->m_type = match[1].str();
      dongle->m_model = match[2].str();
      dongle->m_firmwareVersion = match[3].str();

      if (match[5].matched)
         dongle->m_macAddress = match[5].str();

      if (match[7].matched)
         dongle->m_freq433 = match[7].str();
      if (match[8].matched)
         dongle->m_freq868 = match[8].str();
      if (match[9].matched)
         dongle->m_mode = match[9].str();
   }
   return dongle;
}

const std::string & CDongle::getType() const
{
   return m_type;
}

const std::string & CDongle::getModel() const
{
   return m_model;
}

const std::string & CDongle::getFirmwareVersion() const
{
   return m_firmwareVersion;
}

const std::string & CDongle::getMacAddress() const
{
   return m_macAddress;
}

const std::string & CDongle::getFreq433() const
{
   return m_freq433;
}

const std::string & CDongle::getFreq868() const
{
   return m_freq868;
}

const std::string & CDongle::getMode() const
{
   return m_mode;
}
