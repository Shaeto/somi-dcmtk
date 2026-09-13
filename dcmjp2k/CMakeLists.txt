# declare project
project(dcmjp2k)

# declare include directories which hold for all subdirectories
include_directories(${LIBGROK_INCLUDE_DIRS})

# recurse into subdirectories
foreach(SUBDIR libsrc include apps tests)
  add_subdirectory(${SUBDIR})
endforeach()
