# Compilers/IDE specific configurations
#
message(STATUS "System Name = ${CMAKE_SYSTEM_NAME}")

#activate c++14 (now managed directly with those three lines
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS ON)

if(MSVC)

	#allow solution folders
	SET_PROPERTY(GLOBAL PROPERTY USE_FOLDERS ON)

	#global disable (for all targets)
	#disable warning C4996   Function call with parameters that may be unsafe 
	add_definitions( "/wd4996 /wd4251" )

	#######################################################
	## Activate warning level4, and disable useless ones ##
	#######################################################
	add_definitions("/W4")

	#Multiprocessors compilation
	add_definitions("/MP")
	
	# A lot of level 4 warnings are involved by boost.
	# Use the next link to see how to remove warning 
	#https://svn.boost.org/trac/boost/wiki/Guidelines/WarningsGuidelines
	
	#disable warning C4512: assignment operator could not be generated
	add_definitions( "/wd4512" )
	
	#disable warning C4610: object 'class' can never be instantiated - user-defined constructor required : solution : same as C4512
	add_definitions( "/wd4610" )
	
	#disable warning C4127: conditional expression is constant
	add_definitions( "/wd4127" )

	#disable warning C4100: unreferenced formal parameter
	add_definitions( "/wd4100" )
	
	#disable warning C4714: function 'function' marked as __forceinline not inlined
	add_definitions( "/wd4714" )
	
	#disable warning C4510: 'class' : default constructor could not be generated
	add_definitions( "/wd4510" )

	#disable warning C4505: 'function' : unreferenced local function has been removed
	add_definitions( "/wd4505" )
	
	#disable warning C4503: 'identifier' : decorated name length exceeded, name was truncated
	add_definitions( "/wd4503" )
	
	#to allow BOOST in precompiled header (specify Precompiled Header Memory Allocation Limit) 
	add_definitions("/Zm256")

	#define as Windows7 version
   #macro must be defined when using boost::asio
   #  dont use third party script to get current windows version because it fails with win10 and greaters
   #  so just specify it as Win7 (avoid link with Win8 and Win10 sdk; because they are useless for our app)
	add_definitions(-D_WIN32_WINNT=0x0601)

	# Enable Unicode Win32 APIs (previously propagated by Poco)
	add_definitions(-DUNICODE -D_UNICODE)
	
	#define Rapidjson configuration (make assert throw exceptions)
	add_definitions(-DRAPIDJSON_ASSERT_THROWS=1)

	# Use MSVC static runtime library
	set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

endif()

if(CMAKE_COMPILER_IS_GNUCXX)
	add_definitions("-Wall")

	#optimize binaries in release mode
	set(CMAKE_CXX_FLAGS_RELEASE "${CMAKE_CXX_FLAGS_RELEASE} -s")
	set(CMAKE_C_FLAGS_RELEASE "${CMAKE_C_FLAGS_RELEASE} -s")

	#warning: comparison of unsigned expression < 0 is always false (from boost)
	add_definitions("-Wno-type-limits")

	#warning: unused parameter (from boost)
	add_definitions("-Wno-unused-parameter")
	
	#warning:  typedef ‘value_t’ locally defined but not used [-Wunused-local-typedefs]
	add_definitions("-Wno-unused-local-typedefs")
endif()

if (CMAKE_CXX_COMPILER_ID MATCHES "Clang")
   message("Using CLang")
	add_definitions("-Wall -Wextra -pedantic")
   set(CMAKE_CXX_FLAGS ${CMAKE_CXX_FLAGS} "-stdlib=libc++")
   add_definitions("-Woverloaded-virtual")
   add_definitions("-Wno-unused-parameter")
   add_definitions("-Wno-unused-variable")
   add_definitions("-Wno-extra-semi")
   add_definitions("-Wno-c++11-narrowing")
endif()

# with -fPIC (don't distinguish platforms, already managed by cmake)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

#check eclispe debug options
if(DEBUG_WITH_GCC)
	add_definitions(-DDEBUG)
	add_definitions("-g")

	#allow symbolinfo in output
	add_definitions("-rdynamic")
endif()
