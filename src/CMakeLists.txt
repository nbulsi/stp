# The CLI and tests share the same simulation backend configuration.
add_library(stp_simulation INTERFACE)
target_link_libraries(stp_simulation INTERFACE stp_lib)

if(STP_ENABLE_CUDA)
    add_subdirectory(cuda)
    target_link_libraries(stp_simulation INTERFACE stp_cuda)
    target_compile_definitions(stp_simulation INTERFACE ENABLE_CUDA)
endif()

set(stp_dep_dir "${PROJECT_SOURCE_DIR}/include/stp/dep")
add_executable(stp stp.cpp "${stp_dep_dir}/aig_dependency.cc" "${stp_dep_dir}/idsd_run.cpp")

# The paper target sees the author's extensions before the shared libraries.
add_library(stp_paper OBJECT "${stp_dep_dir}/aig_run.cpp")
target_include_directories(stp_paper PRIVATE "${stp_dep_dir}" "${stp_dep_dir}/lc")
target_include_directories(stp_paper SYSTEM PRIVATE
    "${PROJECT_SOURCE_DIR}/lib/mockturtle/lib/fmt"
    "${PROJECT_SOURCE_DIR}/lib/also/src/core"
)
target_compile_options(stp_paper PRIVATE -mavx2 -mfma)
target_link_libraries(stp_paper PRIVATE stp_lib mockturtle)
find_path(STP_PAPER_Z3_INCLUDE z3.h)
find_library(STP_PAPER_Z3_LIBRARY z3)
if(STP_PAPER_Z3_INCLUDE AND STP_PAPER_Z3_LIBRARY)
    target_compile_definitions(stp_paper PRIVATE BILL_HAS_Z3)
    target_include_directories(stp_paper SYSTEM PRIVATE "${STP_PAPER_Z3_INCLUDE}")
    target_link_libraries(stp_paper PRIVATE "${STP_PAPER_Z3_LIBRARY}")
endif()
target_link_libraries(stp PRIVATE stp_paper)
target_link_libraries(stp PRIVATE stp_simulation alice fmt)
set_target_properties(stp PROPERTIES
    CXX_STANDARD ${STP_CXX_STANDARD}
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
)
