# declare executables
foreach(PROGRAM dcm2img dcmtk)
  DCMTK_ADD_EXECUTABLE(${PROGRAM} ${PROGRAM}.cc)
endforeach()

# make sure executables are linked to the corresponding libraries
if (WITH_LIBGROK)
  target_compile_definitions(dcm2img PRIVATE BUILD_DCM2IMG_AS_DCM2KIMG)
  DCMTK_TARGET_LINK_MODULES(dcm2img dcmjpeg dcmjpls dcmjp2k)
else()
  DCMTK_TARGET_LINK_MODULES(dcm2img dcmjpeg dcmjpls)
endif()
DCMTK_TARGET_LINK_MODULES(dcmtk ofstd)
