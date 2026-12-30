add_executable(BatteryLongSleepTest
  BatteryLongSleepTest.cpp
)

target_include_directories(BatteryLongSleepTest PRIVATE
  ${REPO_ROOT}/src/util
)

target_link_libraries(BatteryLongSleepTest PRIVATE
  crosspoint_test_common
  GTest::gtest_main
)

gtest_discover_tests(BatteryLongSleepTest)
