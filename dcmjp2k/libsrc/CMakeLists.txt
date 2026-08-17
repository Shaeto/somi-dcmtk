# declare additional include directories
include_directories("${dcmjp2k_SOURCE_DIR}/include" "${ofstd_SOURCE_DIR}/include" "${oflog_SOURCE_DIR}/include" "${dcmdata_SOURCE_DIR}/include" "${dcmimgle_SOURCE_DIR}/include" "${dcmimage_SOURCE_DIR}/include")

if (NOT CMAKE_BUILD_TYPE STREQUAL "Debug")
    #set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -msse4.1 -mavx -mavx2 -mfma -msse2")
    set(DCMJP2K_OPT "")
endif()

# create library from source files
DCMTK_ADD_LIBRARY(dcmjp2k
  dipjp2.cpp
  djcodecd.cpp
  djcodece.cpp
  djcparam.cpp
  djdecode.cpp
  djencode.cpp
  djrparam.cpp
  djutils.cpp
  jp2kengine.cpp
  ${DCMJP2K_OPT}
)
DCMTK_TARGET_LINK_MODULES(dcmjp2k ofstd oflog dcmdata dcmimgle dcmimage)
DCMTK_TARGET_LINK_LIBRARIES(dcmjp2k ${LIBGROK_LIBRARIES})

target_include_directories(dcmjp2k PRIVATE ${LIBGROK_INCLUDE_DIRS})

target_link_options(dcmjp2k PUBLIC ${LIBGROK_LDFLAGS})
