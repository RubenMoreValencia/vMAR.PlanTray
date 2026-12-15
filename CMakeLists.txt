cmake_minimum_required(VERSION 3.21)
project(vmar_plantray VERSION 0.1.5 LANGUAGES C)

set(CMAKE_C_STANDARD 23)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

option(PLANTRAY_BUILD_EXAMPLES "Build vMAR.PlanTray examples" ON)
option(PLANTRAY_BUILD_TESTS "Build vMAR.PlanTray contract checks" ON)

add_library(vmar_plantray src/plantray.c)
add_library(vmar::plantray ALIAS vmar_plantray)
set_target_properties(vmar_plantray PROPERTIES EXPORT_NAME plantray)
target_include_directories(vmar_plantray
  PUBLIC $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
         $<INSTALL_INTERFACE:include>)
target_compile_options(vmar_plantray PRIVATE -Wall -Wextra -Werror -pedantic)
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
  target_compile_options(vmar_plantray PRIVATE -fno-fast-math)
endif()
if(UNIX)
  target_link_libraries(vmar_plantray PUBLIC m)
endif()

if(PLANTRAY_BUILD_EXAMPLES)
  add_executable(plantray_quintic_example examples/quintic_reference.c)
  target_link_libraries(plantray_quintic_example PRIVATE vmar::plantray)
  target_compile_options(plantray_quintic_example PRIVATE -Wall -Wextra -Werror -pedantic)
endif()

if(PLANTRAY_BUILD_TESTS)
  enable_testing()
  add_executable(plantray_contract tests/test_plantray.c)
  target_link_libraries(plantray_contract PRIVATE vmar::plantray)
  target_compile_options(plantray_contract PRIVATE -Wall -Wextra -Werror -pedantic)
  add_test(NAME plantray_contract COMMAND plantray_contract)
endif()

include(GNUInstallDirs)
install(TARGETS vmar_plantray EXPORT vmar_plantrayTargets
  ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
  LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
  RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(DIRECTORY include/ DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})
install(EXPORT vmar_plantrayTargets NAMESPACE vmar:: DESTINATION
  ${CMAKE_INSTALL_LIBDIR}/cmake/vmar_plantray)

include(CMakePackageConfigHelpers)
configure_package_config_file(cmake/vmar_plantrayConfig.cmake.in
  ${CMAKE_CURRENT_BINARY_DIR}/vmar_plantrayConfig.cmake
  INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/vmar_plantray)
write_basic_package_version_file(
  ${CMAKE_CURRENT_BINARY_DIR}/vmar_plantrayConfigVersion.cmake
  VERSION ${PROJECT_VERSION} COMPATIBILITY SameMinorVersion)
install(FILES
  ${CMAKE_CURRENT_BINARY_DIR}/vmar_plantrayConfig.cmake
  ${CMAKE_CURRENT_BINARY_DIR}/vmar_plantrayConfigVersion.cmake
  DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/vmar_plantray)
