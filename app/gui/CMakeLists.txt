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
    LogView.cpp
    LogView.h
    MainWindow.cpp
    MainWindow.h
    MemoryModel.cpp
    MemoryModel.h
    RunController.cpp
    RunController.h
    SyntaxHighlighter.cpp
    SyntaxHighlighter.h
)
set_target_properties(pemic_gui PROPERTIES AUTOMOC ON)
target_link_libraries(pemic_gui PRIVATE pemic_core Qt6::Widgets)
