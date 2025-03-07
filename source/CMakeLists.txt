cmake_minimum_required (VERSION 3.15)
project (outsiders CXX)
 
# add seqan3 to search path
list (APPEND CMAKE_PREFIX_PATH "${CMAKE_CURRENT_SOURCE_DIR}/../submodules/seqan3/build_system")
list (APPEND CMAKE_PREFIX_PATH "${CMAKE_CURRENT_SOURCE_DIR}/../submodules/sharg-parser/build_system")
list (APPEND CMAKE_PREFIX_PATH "${CMAKE_CURRENT_SOURCE_DIR}/../submodules/spdlog/cmake")
 
# require seqan3 with a version between >=3.0.0 and <4.0.0
find_package (seqan3 3.0 REQUIRED)
find_package (sharg 1.0 REQUIRED)
add_subdirectory(../submodules/spdlog spdlog)
 
# Function to add sanitizers
function(add_sanitizers target)
    if (CMAKE_BUILD_TYPE STREQUAL "Debug")
        if (CMAKE_CXX_COMPILER_ID MATCHES "Clang" OR CMAKE_CXX_COMPILER_ID MATCHES "GNU")
            target_compile_options(${target} PRIVATE
                -fsanitize=address
                -fsanitize=undefined
                -fno-omit-frame-pointer)
            target_link_options(${target} PRIVATE
                -fsanitize=address
                -fsanitize=undefined
                -fno-omit-frame-pointer)
        endif()
    endif()
endfunction()

# build app with seqan3
add_executable (outsider_build build_index.cpp)
target_link_libraries (outsider_build seqan3::seqan3 sharg::sharg spdlog::spdlog)

add_executable (outsider_search search.cpp)
target_link_libraries (outsider_search seqan3::seqan3 sharg::sharg spdlog::spdlog)

# install both search and build components
install (TARGETS outsider_build RUNTIME DESTINATION bin)
install (TARGETS outsider_search RUNTIME DESTINATION bin)
