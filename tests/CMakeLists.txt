add_executable(
  cfm_tests
  ${CMAKE_SOURCE_DIR}/src/obs/meter_registry.cpp
  test_main.cpp
  test_frame_meter.cpp
  test_separation.cpp
  test_recorded.cpp
  test_luma_grid.cpp
  test_csv_format.cpp
  test_recording.cpp
  test_assessment.cpp
  test_dshow_device_id.cpp
)
target_link_libraries(cfm_tests PRIVATE cfm_core)
target_include_directories(cfm_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/third_party ${CMAKE_SOURCE_DIR}/src/obs)
target_compile_definitions(cfm_tests PRIVATE CFM_TEST_DATA_DIR="${CMAKE_CURRENT_SOURCE_DIR}/data")
add_test(NAME cfm_tests COMMAND cfm_tests)
