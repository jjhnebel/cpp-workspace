#----------------------------------------------------------------
# Generated CMake target import file for configuration "Debug".
#----------------------------------------------------------------

# Commands may need to know the format version.
set(CMAKE_IMPORT_FILE_VERSION 1)

# Import target "libservice::libservice" for configuration "Debug"
set_property(TARGET libservice::libservice APPEND PROPERTY IMPORTED_CONFIGURATIONS DEBUG)
set_target_properties(libservice::libservice PROPERTIES
  IMPORTED_LINK_INTERFACE_LANGUAGES_DEBUG "CXX"
  IMPORTED_LOCATION_DEBUG "${_IMPORT_PREFIX}/lib/libservice.a"
  )

list(APPEND _cmake_import_check_targets libservice::libservice )
list(APPEND _cmake_import_check_files_for_libservice::libservice "${_IMPORT_PREFIX}/lib/libservice.a" )

# Commands beyond this point should not need to know the version.
set(CMAKE_IMPORT_FILE_VERSION)
