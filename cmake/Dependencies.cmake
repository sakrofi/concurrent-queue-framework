include(FetchContent)

# Use extraction time for downloaded files so changed archives trigger rebuilds.
# This policy is available in CMake 3.24 and newer.
if(POLICY CMP0135)
    cmake_policy(SET CMP0135 NEW)
endif()

# Boost 1.85.0. Only its headers are needed; skip Boost's own build scripts.
FetchContent_Declare(
    boost
    URL https://archives.boost.io/release/1.85.0/source/boost_1_85_0.tar.gz
    URL_HASH SHA256=be0d91732d5b0cc6fbb275c7939974457e79b54d6f07ce2e3dfdd68bef883b0b
    SOURCE_SUBDIR unused-header-only-build
)
FetchContent_MakeAvailable(boost)
add_library(boost_headers INTERFACE)
add_library(Boost::headers ALIAS boost_headers)
target_include_directories(boost_headers SYSTEM INTERFACE "${boost_SOURCE_DIR}")

# Queue libraries: preserve the exact revisions used by this project.
FetchContent_Declare(
    rigtorp_spsc
    GIT_REPOSITORY https://github.com/rigtorp/SPSCQueue.git
    GIT_TAG 1053918dbd251fbff69b24ef27fa5d51c29ec2af
)
FetchContent_Declare(
    readerwriterqueue
    GIT_REPOSITORY https://github.com/cameron314/readerwriterqueue.git
    GIT_TAG 6867b56452352acf077fccd5f6cc7e3a8cfde0fb
)

# Catch2 3.5.2, pinned to the release's commit rather than a movable tag.
FetchContent_Declare(
    Catch2
    GIT_REPOSITORY https://github.com/catchorg/Catch2.git
    GIT_TAG 05e10dfccc28c7f973727c54f850237d07d5e10f
)
FetchContent_MakeAvailable(rigtorp_spsc readerwriterqueue Catch2)
list(APPEND CMAKE_MODULE_PATH "${catch2_SOURCE_DIR}/extras")
