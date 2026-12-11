#pragma once

#include <spdlog/common.h>
#include <spdlog/details/file_helper.h>
#include <spdlog/details/null_mutex.h>
#include <spdlog/details/os.h>
#include <spdlog/details/synchronous_factory.h>
#include <spdlog/fmt/fmt.h>
#include <spdlog/sinks/base_sink.h>

#include <chrono>
#include <cerrno>
#include <cstdint>
#include <ctime>
#include <deque>
#include <memory>
#include <mutex>
#include <string>
#include <tuple>
#include <utility>

namespace interpreter_cpp_api
{

   enum class spdlogWeekDay
   {
      Sunday = 0,
      Monday = 1,
      Tuesday = 2,
      Wednesday = 3,
      Thursday = 4,
      Friday = 5,
      Saturday = 6
   };


   // Generate filenames using the beginning of the weekly period.
   //
   // Example:
   // interpreter.log -> interpreter_2026-12-07.log
   //
   struct spdlogWeeklyFilenameCalculator
   {
      static spdlog::filename_t calc_filename(
         const spdlog::filename_t& filename,
         const std::tm& week_tm)
      {
         spdlog::filename_t basename;
         spdlog::filename_t extension;

         std::tie(basename, extension) =
            spdlog::details::file_helper::split_by_extension(
               filename);

         return spdlog::fmt_lib::format(
            SPDLOG_FMT_STRING(
               SPDLOG_FILENAME_T("{}_{:04d}-{:02d}-{:02d}{}")),
            basename,
            week_tm.tm_year + 1900,
            week_tm.tm_mon + 1,
            week_tm.tm_mday,
            extension);
      }
   };


   // Weekly rotating file sink.
   //
   template <
      typename Mutex,
      typename FileNameCalc = spdlogWeeklyFilenameCalculator>
   class spdlogWeeklyFileSink final
      : public spdlog::sinks::base_sink<Mutex>
   {
   public:

      explicit spdlogWeeklyFileSink(
         spdlog::filename_t base_filename,
         spdlogWeekDay rotation_day = spdlogWeekDay::Monday,
         int rotation_hour = 0,
         int rotation_minute = 0,
         bool truncate = false,
         std::uint16_t max_files = 0,
         const spdlog::file_event_handlers& event_handlers = {})
         : base_filename_(std::move(base_filename)),
         rotation_day_(static_cast<int>(rotation_day)),
         rotation_hour_(rotation_hour),
         rotation_minute_(rotation_minute),
         file_helper_(event_handlers),
         truncate_(truncate),
         max_files_(max_files)
      {
         if (rotation_day_ < 0 || rotation_day_ > 6 ||
             rotation_hour_ < 0 || rotation_hour_ > 23 ||
             rotation_minute_ < 0 || rotation_minute_ > 59)
         {
            spdlog::throw_spdlog_ex(
               "spdlogWeeklyFileSink: Invalid rotation parameters");
         }

         const auto now = spdlog::log_clock::now();

         current_period_tp_ = period_start_(now);
         rotation_tp_ = shift_week_(current_period_tp_, 1);

         file_helper_.open(
            filename_for_period_(current_period_tp_),
            truncate_);

         if (max_files_ > 0)
         {
            init_filenames_();
         }
      }


      spdlog::filename_t filename()
      {
         std::lock_guard<Mutex> lock(this->mutex_);

         return file_helper_.filename();
      }


   protected:

      void sink_it_(
         const spdlog::details::log_msg& msg) override
      {
         const bool should_rotate = msg.time >= rotation_tp_;

         if (should_rotate)
         {
            const auto new_period = period_start_(msg.time);
            const auto next_rotation = shift_week_(new_period, 1);
            const auto new_filename =
               filename_for_period_(new_period);

            file_helper_.open(new_filename, truncate_);

            current_period_tp_ = new_period;
            rotation_tp_ = next_rotation;
         }

         spdlog::memory_buf_t formatted;

         this->formatter_->format(msg, formatted);

         file_helper_.write(formatted);

         // Perform cleanup after writing the log message.
         if (should_rotate && max_files_ > 0)
         {
            delete_old_();
         }
      }


      void flush_() override
      {
         file_helper_.flush();
      }


   private:

      using time_point = spdlog::log_clock::time_point;


      static std::tm localtime_(time_point tp)
      {
         return spdlog::details::os::localtime(
            spdlog::log_clock::to_time_t(tp));
      }


      static time_point to_time_point_(std::tm date)
      {
         // Let mktime determine daylight saving time.
         date.tm_isdst = -1;

         const std::time_t timestamp = std::mktime(&date);

         if (timestamp == static_cast<std::time_t>(-1))
         {
            spdlog::throw_spdlog_ex(
               "spdlogWeeklyFileSink: Invalid calendar date");
         }

         return spdlog::log_clock::from_time_t(timestamp);
      }


      // Return the beginning of the weekly period containing tp.
      //
      // For a rotation on Monday at 06:00:
      // Monday 05:59 belongs to the previous period.
      // Monday 06:00 belongs to the new period.
      //
      time_point period_start_(time_point tp) const
      {
         std::tm date = localtime_(tp);

         const int days_since_rotation =
            (date.tm_wday - rotation_day_ + 7) % 7;

         date.tm_mday -= days_since_rotation;
         date.tm_hour = rotation_hour_;
         date.tm_min = rotation_minute_;
         date.tm_sec = 0;

         auto period = to_time_point_(date);

         if (period > tp)
         {
            date.tm_mday -= 7;
            period = to_time_point_(date);
         }

         return period;
      }


      // Shift by calendar weeks, not by a fixed duration.
      // This preserves the local rotation time across DST changes.
      //
      time_point shift_week_(time_point tp, int weeks) const
      {
         std::tm date = localtime_(tp);

         date.tm_mday += weeks * 7;
         date.tm_hour = rotation_hour_;
         date.tm_min = rotation_minute_;
         date.tm_sec = 0;

         return to_time_point_(date);
      }


      spdlog::filename_t filename_for_period_(
         time_point period) const
      {
         return FileNameCalc::calc_filename(
            base_filename_,
            localtime_(period));
      }


      // Recover existing consecutive weekly files at startup.
      //
      void init_filenames_()
      {
         auto period = current_period_tp_;

         for (std::size_t i = 0; i < max_files_; ++i)
         {
            auto filename = filename_for_period_(period);

            if (!spdlog::details::os::path_exists(filename))
            {
               break;
            }

            filenames_.push_front(std::move(filename));

            period = shift_week_(period, -1);
         }
      }


      // Keep at most max_files_ known files, including
      // the currently opened file.
      //
      void delete_old_()
      {
         const auto current_filename = file_helper_.filename();

         if (filenames_.empty() ||
             filenames_.back() != current_filename)
         {
            filenames_.push_back(current_filename);
         }

         while (filenames_.size() > max_files_)
         {
            const auto& old_filename = filenames_.front();

            if (spdlog::details::os::remove_if_exists(
               old_filename) != 0)
            {
               spdlog::throw_spdlog_ex(
                  "spdlogWeeklyFileSink: Failed removing file " +
                  spdlog::details::os::filename_to_str(
                     old_filename),
                  errno);
            }

            filenames_.pop_front();
         }
      }


   private:

      spdlog::filename_t base_filename_;

      int rotation_day_;
      int rotation_hour_;
      int rotation_minute_;

      time_point current_period_tp_;
      time_point rotation_tp_;

      spdlog::details::file_helper file_helper_;

      bool truncate_;
      std::uint16_t max_files_;

      std::deque<spdlog::filename_t> filenames_;
   };


   using spdlogWeeklyFileSink_mt =
      spdlogWeeklyFileSink<std::mutex>;

   using spdlogWeeklyFileSink_st =
      spdlogWeeklyFileSink<spdlog::details::null_mutex>;


   template <typename Factory = spdlog::synchronous_factory>
   inline std::shared_ptr<spdlog::logger> spdlogWeeklyLogger_mt(
      const std::string& logger_name,
      const spdlog::filename_t& filename,
      spdlogWeekDay rotation_day = spdlogWeekDay::Monday,
      int rotation_hour = 0,
      int rotation_minute = 0,
      bool truncate = false,
      std::uint16_t max_files = 0,
      const spdlog::file_event_handlers& event_handlers = {})
   {
      return Factory::template create<spdlogWeeklyFileSink_mt>(
         logger_name,
         filename,
         rotation_day,
         rotation_hour,
         rotation_minute,
         truncate,
         max_files,
         event_handlers);
   }


   template <typename Factory = spdlog::synchronous_factory>
   inline std::shared_ptr<spdlog::logger> spdlogWeeklyLogger_st(
      const std::string& logger_name,
      const spdlog::filename_t& filename,
      spdlogWeekDay rotation_day = spdlogWeekDay::Monday,
      int rotation_hour = 0,
      int rotation_minute = 0,
      bool truncate = false,
      std::uint16_t max_files = 0,
      const spdlog::file_event_handlers& event_handlers = {})
   {
      return Factory::template create<spdlogWeeklyFileSink_st>(
         logger_name,
         filename,
         rotation_day,
         rotation_hour,
         rotation_minute,
         truncate,
         max_files,
         event_handlers);
   }
} // namespace interpreter_cpp_api