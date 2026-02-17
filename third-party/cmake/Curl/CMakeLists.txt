include( FetchContent )

FetchContent_Declare(
  curl
  GIT_REPOSITORY https://github.com/curl/curl.git
  GIT_TAG        curl-8_18_0
)

set( BUILD_CURL_EXE    OFF CACHE INTERNAL "" )
set( BUILD_TESTING     OFF CACHE INTERNAL "" )
set( BUILD_SHARED_LIBS OFF CACHE INTERNAL "" )
set( HTTP_ONLY         ON  CACHE INTERNAL "" )
set( CURL_USE_LIBPSL   OFF CACHE INTERNAL "" )

FetchContent_MakeAvailable( curl )
