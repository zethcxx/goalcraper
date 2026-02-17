project( third_party LANGUAGES CXX C )
set( ROOT_DIR ${CMAKE_CURRENT_SOURCE_DIR} )

add_library( ExtraDeps INTERFACE )

# --------------- EXTERNAL ---------------
add_subdirectory( ${ROOT_DIR}/cmake/Curl    )
add_subdirectory( ${ROOT_DIR}/cmake/LibXml2 )

target_link_libraries( ExtraDeps INTERFACE
    CURL::libcurl
    LibXml2::LibXml2
)
