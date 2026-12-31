cmake_minimum_required(VERSION 3.8)
project(hdbscan_cpp CXX)

find_package(ament_cmake REQUIRED)

file(GLOB SOURCES CONFIGURE_DEPENDS HDBSCAN-CPP/*/*.cpp)
add_library(${PROJECT_NAME} STATIC ${SOURCES})
target_compile_features(${PROJECT_NAME} PUBLIC cxx_std_14)
set_target_properties(${PROJECT_NAME} PROPERTIES POSITION_INDEPENDENT_CODE ON)
target_include_directories(${PROJECT_NAME} PUBLIC
  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/HDBSCAN-CPP>
  $<INSTALL_INTERFACE:include/${PROJECT_NAME}>)

# Headers include each other by relative path, so keep the folder layout.
install(DIRECTORY HDBSCAN-CPP/ DESTINATION include/${PROJECT_NAME}
  FILES_MATCHING PATTERN "*.hpp" PATTERN ".vscode" EXCLUDE)
install(TARGETS ${PROJECT_NAME} EXPORT export_${PROJECT_NAME} ARCHIVE DESTINATION lib)
ament_export_targets(export_${PROJECT_NAME} HAS_LIBRARY_TARGET)

ament_package()
