#pragma once
#include <boost/date_time/posix_time/posix_time.hpp>

namespace shared { namespace dateTime {

   //--------------------------------------------------------------
   /// \brief	Simple container of a data time.
   /// The container makes boost::posix_time::ptime usable in notifications (which cannot use template types directly).
   //--------------------------------------------------------------
   class CDateTimeContainer
   {
   public:
      //--------------------------------------------------------------
      /// \brief	Constructor (initialized to now)
      //--------------------------------------------------------------
      CDateTimeContainer();

      //--------------------------------------------------------------
      /// \brief	Constructor
      /// \param [in]   time  The initialization value
      //--------------------------------------------------------------
      explicit CDateTimeContainer(const boost::posix_time::ptime & time);

      //--------------------------------------------------------------
      /// \brief	Destructor
      //--------------------------------------------------------------
      virtual ~CDateTimeContainer();

      //--------------------------------------------------------------
      /// \brief	Get the date time as boost posix_time format
      /// \return	the date time as boost posix_time format
      //--------------------------------------------------------------
      boost::posix_time::ptime getBoostDateTime() const;

   private:
      //--------------------------------------------------------------
      /// \brief	The time container
      //--------------------------------------------------------------
      boost::posix_time::ptime m_time;
   };

} } //namespace shared::dateTime