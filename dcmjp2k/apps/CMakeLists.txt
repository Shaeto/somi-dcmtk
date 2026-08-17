# declare additional include directories
include_directories("${dcmjp2k_SOURCE_DIR}/include" "${ofstd_SOURCE_DIR}/include" "${oflog_SOURCE_DIR}/include" "${dcmdata_SOURCE_DIR}/include" "${dcmimgle_SOURCE_DIR}/include" "${dcmimage_SOURCE_DIR}/include" ${ZLIB_INCDIR} ${LIBTIFF_INCDIR} ${LIBPNG_INCDIR})

# declare executables
foreach(PROGRAM dcmcjp2k dcmdjp2k)
  DCMTK_ADD_EXECUTABLE(${PROGRAM} ${PROGRAM}.cpp)
endforeach()

# make sure executables are linked to the corresponding libraries
DCMTK_TARGET_LINK_MODULES(dcmcjp2k dcmjp2k dcmjpls dcmjpeg dcmimage dcmimgle dcmdata oflog ofstd)
DCMTK_TARGET_LINK_MODULES(dcmdjp2k dcmjp2k dcmimage dcmimgle dcmdata oflog ofstd)
