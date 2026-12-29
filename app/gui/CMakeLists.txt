# The window. Needs Qt 6, so it is built only with -DPEMIC_GUI=ON.
find_package(Qt6 REQUIRED COMPONENTS Widgets)

qt_add_executable(pemic_gui WIN32
    main.cpp
    ComputerView.cpp
    ComputerView.h
    ControlPanel.cpp
    ControlPanel.h
    EditorPanel.cpp
    EditorPanel.h
    HelpPanel.cpp
    HelpPanel.h
    HelpTopics.cpp
    HelpTopics.h
    LogView.cpp
    LogView.h
    MainWindow.cpp
    MainWindow.h
    MemoryModel.cpp
    MemoryModel.h
    RunController.cpp
    RunController.h
    SaveFile.cpp
    SaveFile.h
    SwitchButton.cpp
    SwitchButton.h
    SyntaxHighlighter.cpp
    SyntaxHighlighter.h
)
set_target_properties(pemic_gui PROPERTIES AUTOMOC ON)
target_link_libraries(pemic_gui PRIVATE pemic_core Qt6::Widgets)

# The icon of the window on every system, and of the .exe file on Windows
qt_add_resources(pemic_gui icons PREFIX "/" BASE ../icons FILES ../icons/computer.ico)
if(WIN32)
    configure_file(version.rc.in version.rc @ONLY)
    target_sources(pemic_gui PRIVATE ../icons/icon.rc ${CMAKE_CURRENT_BINARY_DIR}/version.rc)
endif()

# The pages and pictures of Help are inside the program, so there are no files to lose
file(GLOB HELP_FILES CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/../help/*.html ${CMAKE_CURRENT_SOURCE_DIR}/../help/pictures/*.png)
qt_add_resources(pemic_gui help PREFIX "/help" BASE ../help FILES ${HELP_FILES})

# So are the licenses: whoever gets only the .exe file must have them too
qt_add_resources(pemic_gui licenses PREFIX "/help" BASE ../.. FILES
    ../../LICENSE.txt
    ../../licenses/GPL-3.0.txt
    ../../licenses/LGPL-3.0.txt
    ../../licenses/THIRD_PARTY_LICENSES.txt
)
