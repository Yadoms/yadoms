#pragma once
#include <boost/date_time/posix_time/posix_time.hpp>

namespace shared { namespace dateTime {

   //--------------------------------------------------------------
   /// \brief	Simple container of a data time.
   /// Formatting is based on Boost posix_time values.
   //--------------------------------------------------------------
	class CFormat
	{
	public:
		//--------------------------------------------------------------
		/// \brief	Format a boost time with given format 
		/// \return	a string
		//--------------------------------------------------------------
		static std::string format(const boost::posix_time::ptime& time, const std::string& boostFormat);

		//--------------------------------------------------------------
		/// \brief	Format a the NOW dataTime with given format 
		/// \return	a string
		//--------------------------------------------------------------
		static std::string formatNow(const std::string& boostFormat);
	};

} } //namespace shared::dateTime