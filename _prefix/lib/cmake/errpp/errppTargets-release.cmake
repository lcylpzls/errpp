#----------------------------------------------------------------
# Generated CMake target import file for configuration "Release".
#----------------------------------------------------------------

# Commands may need to know the format version.
set(CMAKE_IMPORT_FILE_VERSION 1)

# Import target "errpp::errpp" for configuration "Release"
set_property(TARGET errpp::errpp APPEND PROPERTY IMPORTED_CONFIGURATIONS RELEASE)
set_target_properties(errpp::errpp PROPERTIES
  IMPORTED_LINK_INTERFACE_LANGUAGES_RELEASE "CXX"
  IMPORTED_LOCATION_RELEASE "${_IMPORT_PREFIX}/lib/liberrpp.a"
  )

list(APPEND _cmake_import_check_targets errpp::errpp )
list(APPEND _cmake_import_check_files_for_errpp::errpp "${_IMPORT_PREFIX}/lib/liberrpp.a" )

# Import target "errpp::errpp_jsonpp_vendor" for configuration "Release"
set_property(TARGET errpp::errpp_jsonpp_vendor APPEND PROPERTY IMPORTED_CONFIGURATIONS RELEASE)
set_target_properties(errpp::errpp_jsonpp_vendor PROPERTIES
  IMPORTED_LINK_INTERFACE_LANGUAGES_RELEASE "C"
  IMPORTED_LOCATION_RELEASE "${_IMPORT_PREFIX}/lib/liberrpp_jsonpp_vendor.a"
  )

list(APPEND _cmake_import_check_targets errpp::errpp_jsonpp_vendor )
list(APPEND _cmake_import_check_files_for_errpp::errpp_jsonpp_vendor "${_IMPORT_PREFIX}/lib/liberrpp_jsonpp_vendor.a" )

# Commands beyond this point should not need to know the version.
set(CMAKE_IMPORT_FILE_VERSION)
