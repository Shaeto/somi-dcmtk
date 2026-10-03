# declare additional include directories
include_directories("${dcmjp2k_SOURCE_DIR}/include" "${ofstd_SOURCE_DIR}/include" "${oflog_SOURCE_DIR}/include" "${dcmdata_SOURCE_DIR}/include" "${dcmimgle_SOURCE_DIR}/include" "${dcmimage_SOURCE_DIR}/include")

if (NOT CMAKE_BUILD_TYPE STREQUAL "Debug")
    set(DCMJP2K_OPT "")
endif()

# create library from source files
DCMTK_ADD_LIBRARY(dcmjp2k
  dcpixistream.cc
  dipjp2.cc
  djcodecd.cc
  djcodece.cc
  djcparam.cc
  djdecode.cc
  djencode.cc
  djrparam.cc
  djutils.cc
  jp2kengine.cc
  ${DCMJP2K_OPT}
)
DCMTK_TARGET_LINK_MODULES(dcmjp2k ofstd oflog dcmdata dcmimgle dcmimage)
DCMTK_TARGET_LINK_LIBRARIES(dcmjp2k GROK::grokj2k)
