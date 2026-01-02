cmake_minimum_required(VERSION 3.10)
project(webrtc_rviz_panel)

find_package(ament_cmake REQUIRED)
find_package(ament_cmake_ros REQUIRED)
find_package(rclcpp REQUIRED)
find_package(std_msgs REQUIRED)
find_package(rviz_common REQUIRED)
find_package(pluginlib REQUIRED)
find_package(Qt5 REQUIRED COMPONENTS Widgets)

# QtWebEngineWidgets는 선택적 - 있으면 사용, 없으면 외부 브라우저 사용
find_package(Qt5 QUIET COMPONENTS WebEngineWidgets)
set(USE_WEBENGINE ${Qt5WebEngineWidgets_FOUND})
if(USE_WEBENGINE)
  message(STATUS "Qt5WebEngineWidgets found - using embedded web view")
else()
  message(STATUS "Qt5WebEngineWidgets not found - using external browser")
endif()

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC OFF)
set(CMAKE_AUTORCC OFF)

qt5_wrap_cpp(MOC_FILES
  include/webrtc_rviz_panel/webrtc_rviz_panel.hpp
)

add_library(${PROJECT_NAME} SHARED
  src/webrtc_rviz_panel.cpp
  ${MOC_FILES}
)

target_include_directories(${PROJECT_NAME} PUBLIC
  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
  $<INSTALL_INTERFACE:include>
)

ament_target_dependencies(${PROJECT_NAME}
  rclcpp std_msgs rviz_common pluginlib
)

target_link_libraries(${PROJECT_NAME}
  Qt5::Widgets
)

if(USE_WEBENGINE)
  target_link_libraries(${PROJECT_NAME} Qt5::WebEngineWidgets)
  target_compile_definitions(${PROJECT_NAME} PRIVATE USE_WEBENGINE)
endif()

install(TARGETS ${PROJECT_NAME}
  EXPORT export_${PROJECT_NAME}
  ARCHIVE DESTINATION lib
  LIBRARY DESTINATION lib
  RUNTIME DESTINATION bin
)

install(DIRECTORY include/
  DESTINATION include
)

install(FILES rviz_common_plugins.xml
  DESTINATION share/${PROJECT_NAME}
)

ament_export_include_directories(include)
ament_export_targets(export_${PROJECT_NAME})
pluginlib_export_plugin_description_file(rviz_common rviz_common_plugins.xml)

ament_package()

