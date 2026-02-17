include( FetchContent )

FetchContent_Declare(
  LibXml2
  GIT_REPOSITORY https://gitlab.gnome.org/GNOME/libxml2.git
  GIT_TAG        2.15
)

set( LIBXML2_WITH_PYTHON   OFF CACHE INTERNAL "" )
set( LIBXML2_WITH_TESTS    OFF CACHE INTERNAL "" )
set( LIBXML2_WITH_PROGRAMS OFF CACHE INTERNAL "" )
set( BUILD_SHARED_LIBS     OFF CACHE INTERNAL "" )

set( LIBXML2_WITH_ICU      OFF CACHE INTERNAL "" )
set( LIBXML2_WITH_LZMA     OFF CACHE INTERNAL "" )
set( LIBXML2_WITH_ZLIB     OFF CACHE INTERNAL "" )

FetchContent_MakeAvailable( LibXml2)
