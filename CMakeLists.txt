cmake_minimum_required(VERSION 3.21)
project(folio-pdf-toolkit VERSION 0.1.0 LANGUAGES CXX)

# Like Folio: a build that names no prefix is meant for /usr, where the
# package puts the binary and the plugin.
if(CMAKE_INSTALL_PREFIX_INITIALIZED_TO_DEFAULT)
  set(CMAKE_INSTALL_PREFIX /usr CACHE PATH "Install prefix" FORCE)
endif()
include(GNUInstallDirs)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

include(CTest)

find_package(Qt6 REQUIRED COMPONENTS Core Gui Qml Quick Concurrent Svg Pdf)
if(BUILD_TESTING)
  find_package(Qt6 REQUIRED COMPONENTS Test)
endif()

qt_standard_project_setup()

# The window and the plugin's own pictures and translations travel inside a
# binary, so one file can be dropped into the plugin's folder and work. The
# tests carry the same resources, so they load the real window.
function(toolkit_add_resources target)
  qt_add_resources(${target} "ui"
    PREFIX "/"
    BASE "${CMAKE_CURRENT_SOURCE_DIR}/ui"
    FILES
      ui/Main.qml
      ui/format.js
      ui/components/Chip.qml
      ui/components/ChoiceRow.qml
      ui/components/FileList.qml
      ui/components/OutputPanel.qml
      ui/components/PrimaryButton.qml
      ui/components/ProgressBar.qml
      ui/components/SmallButton.qml
      ui/components/TextEntry.qml
      ui/components/ToolCard.qml
      ui/views/CompressView.qml
      ui/views/ExtractView.qml
      ui/views/ImagesView.qml
      ui/views/MergeView.qml
      ui/views/SplitView.qml
  )
  qt_add_resources(${target} "plugin_assets"
    PREFIX "/"
    BASE "${CMAKE_CURRENT_SOURCE_DIR}/plugin"
    FILES
      plugin/icons/compress.svg
      plugin/icons/extract.svg
      plugin/icons/images.svg
      plugin/icons/merge.svg
      plugin/icons/pdf-toolkit.svg
      plugin/icons/split.svg
      plugin/i18n/en.json
      plugin/i18n/es.json
  )
  qt_add_resources(${target} "app_icon"
    PREFIX "/"
    BASE "${CMAKE_CURRENT_SOURCE_DIR}/packaging"
    FILES packaging/folio-pdf-toolkit.svg
  )
endfunction()

qt_add_executable(folio-pdf-toolkit
  src/main.cpp
  src/catalog.cpp
  src/catalog.h
  src/dependencies.cpp
  src/dependencies.h
  src/iconimage.cpp
  src/iconimage.h
  src/items.cpp
  src/items.h
  src/pdfpages.cpp
  src/pdfpages.h
  src/processing/commands.cpp
  src/processing/commands.h
  src/processing/inspect.cpp
  src/processing/inspect.h
  src/processing/pages.cpp
  src/processing/pages.h
  src/processing/pictures.cpp
  src/processing/pictures.h
  src/processing/runner.cpp
  src/processing/runner.h
  src/theme.cpp
  src/theme.h
  src/toolcontroller.cpp
  src/toolcontroller.h
  src/tools.cpp
  src/tools.h
)

target_link_libraries(folio-pdf-toolkit PRIVATE
  Qt6::Core Qt6::Gui Qt6::Qml Qt6::Quick Qt6::Concurrent Qt6::Svg Qt6::Pdf
)

toolkit_add_resources(folio-pdf-toolkit)

install(TARGETS folio-pdf-toolkit RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(FILES packaging/folio-pdf-toolkit.desktop
        DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
install(FILES packaging/folio-pdf-toolkit.svg
        DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps)

# The plugin Folio reads, exactly as the user install lays it out.
set(folio_plugin_dir ${CMAKE_INSTALL_DATADIR}/folio/plugins/pdf-toolkit)
install(FILES plugin/manifest.json DESTINATION ${folio_plugin_dir})
install(PROGRAMS plugin/items plugin/launch DESTINATION ${folio_plugin_dir})
install(DIRECTORY plugin/icons plugin/i18n DESTINATION ${folio_plugin_dir})

if(BUILD_TESTING)
  qt_add_executable(toolkit_tests
    tests/toolkit_tests.cpp
    src/catalog.cpp
    src/catalog.h
    src/dependencies.cpp
    src/dependencies.h
    src/items.cpp
    src/items.h
    src/theme.cpp
    src/theme.h
    src/tools.cpp
    src/tools.h
  )
  target_include_directories(toolkit_tests PRIVATE src)
  target_compile_definitions(toolkit_tests PRIVATE SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
  target_link_libraries(toolkit_tests PRIVATE Qt6::Core Qt6::Gui Qt6::Test Qt6::Concurrent)

  add_test(NAME toolkit_tests COMMAND toolkit_tests)
  add_test(NAME plugin_contract
    COMMAND "${CMAKE_CURRENT_SOURCE_DIR}/tests/plugin_contract.sh"
            "$<TARGET_FILE:folio-pdf-toolkit>"
            "${CMAKE_CURRENT_SOURCE_DIR}/plugin")
  add_test(NAME install_contract
    COMMAND "${CMAKE_CURRENT_SOURCE_DIR}/tests/install_contract.sh"
            "${CMAKE_CURRENT_SOURCE_DIR}")

  qt_add_executable(processing_tests
    tests/processing_tests.cpp
    src/catalog.cpp
    src/catalog.h
    src/dependencies.cpp
    src/dependencies.h
    src/iconimage.cpp
    src/iconimage.h
    src/pdfpages.cpp
    src/pdfpages.h
    src/processing/commands.cpp
    src/processing/commands.h
    src/processing/inspect.cpp
    src/processing/inspect.h
    src/processing/pages.cpp
    src/processing/pages.h
    src/processing/pictures.cpp
    src/processing/pictures.h
    src/processing/runner.cpp
    src/processing/runner.h
    src/theme.cpp
    src/theme.h
    src/toolcontroller.cpp
    src/toolcontroller.h
    src/tools.cpp
    src/tools.h
  )
  target_include_directories(processing_tests PRIVATE src)
  target_link_libraries(processing_tests PRIVATE
    Qt6::Core Qt6::Gui Qt6::Qml Qt6::Quick Qt6::Test Qt6::Concurrent Qt6::Svg Qt6::Pdf)
  toolkit_add_resources(processing_tests)

  add_test(NAME processing_tests COMMAND processing_tests)
  # The built-in picture writer and the window need a GUI application, never
  # a screen.
  set_tests_properties(processing_tests PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
endif()
