if (NOT TARGET fmt)
  add_library(fmt INTERFACE) # v6.3.0
  target_include_directories(fmt SYSTEM INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/fmt)
  target_compile_definitions(fmt INTERFACE FMT_HEADER_ONLY)
endif()

if(NOT TARGET alice)
    add_subdirectory(alice)
endif()

# Vendored lsils/mockturtle at a113aa4491ffa6eac8ca99a93d81c365a45358d7.
function(stp_add_mockturtle)
    set(CMAKE_POLICY_DEFAULT_CMP0077 NEW)
    set(MOCKTURTLE_BUILD_EXAMPLES OFF)
    set(MOCKTURTLE_BUILD_TESTS OFF)
    set(MOCKTURTLE_BUILD_EXPERIMENTS OFF)
    add_subdirectory(mockturtle EXCLUDE_FROM_ALL)
endfunction()
stp_add_mockturtle()
