#pragma once
#include <vector>

namespace shared::communication
{
   //--------------------------------------------------------------
   /// \brief	This class manage a raw data buffer
   // template T is the type of data contained in the buffer
   //--------------------------------------------------------------
   template <class T>
   class CBuffer
   {
   public:
      //--------------------------------------------------------------
      /// \brief	                     Empty buffer constructor
      /// \param[in] size              Buffer size
      //--------------------------------------------------------------
      explicit CBuffer(std::size_t size) :
         _buffer(size)
      {
      }

      //--------------------------------------------------------------
      /// \brief	                     Contructor from array (with data copy)
      /// \param[in] buffer            A raw buffer 
      /// \param[in] size              Buffer size
      //--------------------------------------------------------------
      CBuffer(const T* buffer, std::size_t size)
      {
         if (size > 0 && buffer != nullptr)
            _buffer.assign(buffer, buffer + size);
      }

      //--------------------------------------------------------------
      /// \brief	                     Contructor from vector (with data copy)
      /// \param[in] src               Source vector
      //--------------------------------------------------------------
      explicit CBuffer(const std::vector<T>& src) :
         _buffer(src)
      {
      }

      //--------------------------------------------------------------
      /// \brief	                     Copy constructor (copy all the buffer, with its content)
      /// \param[in] src               Source buffer
      //--------------------------------------------------------------
      CBuffer(const CBuffer& src) = default;

      //--------------------------------------------------------------
      /// \brief	                     Copy constructor (copy all the buffer, with its content)
      /// \param[in] src               Source buffer
      //--------------------------------------------------------------
      CBuffer& operator =(const CBuffer& src) = default;

      //--------------------------------------------------------------
      /// \brief	                     Copy from vector
      /// \param[in] src               Source vector
      //--------------------------------------------------------------
      CBuffer& operator =(const std::vector<T>& src)
      {
         _buffer = src;
         return *this;
      }

      //--------------------------------------------------------------
      /// \brief	                     Destructor
      //--------------------------------------------------------------
      virtual ~CBuffer() = default;

      //--------------------------------------------------------------
      /// \brief	                     Resize the buffer
      /// \param[in] newSize           The new buffer size
      /// \param[in] preserveContent   Copy the content to the new buffer
      //--------------------------------------------------------------
      void resize(std::size_t newSize, bool preserveContent = true)
      {
         if (!preserveContent)
            _buffer.clear();
         _buffer.resize(newSize);
      }

      //--------------------------------------------------------------
      /// \brief	                     Get the buffer size
      /// \return                      The buffer size (in nb of elements)
      //--------------------------------------------------------------
      std::size_t size() const
      {
         return _buffer.size();
      }

      //--------------------------------------------------------------
      /// \brief	                     Get the first buffer element
      /// \return                      Returns a pointer to the beginning of the buffer
      //--------------------------------------------------------------
      T* begin()
      {
         return _buffer.data();
      }

      //--------------------------------------------------------------
      /// \brief	                     Get the first buffer element
      /// \return                      Returns a pointer to the beginning of the buffer
      //--------------------------------------------------------------
      const T* begin() const
      {
         return _buffer.data();
      }

      //--------------------------------------------------------------
      /// \brief	                     Get the end of the buffer (after last element)
      /// \return                      Returns a pointer to the end of the buffer
      //--------------------------------------------------------------
      T* end()
      {
         return _buffer.data() + _buffer.size();
      }

      //--------------------------------------------------------------
      /// \brief	                     Get the end of the buffer (after last element)
      /// \return                      Returns a pointer to the end of the buffer
      //--------------------------------------------------------------
      const T* end() const
      {
         return _buffer.data() + _buffer.size();
      }

      //--------------------------------------------------------------
      /// \brief	                     Get an element
      /// \return                      The element at specified index
      //--------------------------------------------------------------
      T& operator [](std::size_t index)
      {
         return _buffer[index];
      }

      //--------------------------------------------------------------
      /// \brief	                     Get an element
      /// \return                      The element at specified index
      //--------------------------------------------------------------
      const T& operator [](std::size_t index) const
      {
         return _buffer[index];
      }

   private:
      std::vector<T> _buffer;
   };
}



