cmake_minimum_required(VERSION 3.10)
project(webrtc_rviz_panel)

find_package(ament_cmake REQUIRED)
find_package(ament_cmake_ros REQUIRED)
find_package(rclcpp REQUIRED)
find_package(std_msgs REQUIRED)
find_package(rviz_common REQUIRED)
find_package(pluginlib REQUIRED)
find_package(Qt5 REQUIRED COMPONENTS Widgets)

# QtWebEngineWidgets는 선택적.
# 주의: 빌드 머신에는 dev 패키지가 있어도, 실행 머신에 런타임 라이브러리/리소스가 없으면
#       RViz 플러그인 로딩 자체가 실패(“qtwebengine을 찾을 수 없음”류)할 수 있습니다.
#
# 기본값은 AUTO 대신 OFF로 두어(안전한 기본), 원하면 명시적으로 켜도록 합니다.
set(WEBRTC_RVIZ_PANEL_WEBENGINE "OFF" CACHE STRING "QtWebEngine embedded web view (OFF|AUTO|ON)")
set_property(CACHE WEBRTC_RVIZ_PANEL_WEBENGINE PROPERTY STRINGS OFF AUTO ON)

set(USE_WEBENGINE FALSE)
if(WEBRTC_RVIZ_PANEL_WEBENGINE STREQUAL "ON")
  find_package(Qt5 REQUIRED COMPONENTS WebEngineWidgets)
  set(USE_WEBENGINE TRUE)
elseif(WEBRTC_RVIZ_PANEL_WEBENGINE STREQUAL "AUTO")
  find_package(Qt5 QUIET COMPONENTS WebEngineWidgets)
  set(USE_WEBENGINE ${Qt5WebEngineWidgets_FOUND})
endif()

if(USE_WEBENGINE)
  message(STATUS "WebEngine: enabled (embedded web view)")
else()
  message(STATUS "WebEngine: disabled (external browser fallback)")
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

