# declare executables
DCMTK_ADD_TEST_EXECUTABLE(dcmjp2k_tests
  test_data.cc
  tjp2k.cc
  thdr.cc
  tests.cc
)

# make sure executables are linked to the corresponding libraries
DCMTK_TARGET_LINK_MODULES(dcmjp2k_tests dcmjp2k)

# This macro parses tests.cc and registers all tests
DCMTK_ADD_TESTS(dcmjp2k)
