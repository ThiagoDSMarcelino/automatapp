find_package(Qt6 REQUIRED COMPONENTS Widgets Concurrent)

qt_standard_project_setup()
qt_add_executable(automatapp main.cpp
    main_window/main_window.h main_window/main_window.cpp main_window/main_window.ui
    alphabet_dialog/alphabet_dialog.h alphabet_dialog/alphabet_dialog.cpp alphabet_dialog/alphabet_dialog.ui
    diagram/diagram_scene.h diagram/diagram_scene.cpp
    diagram/diagram_view.h diagram/diagram_view.cpp
    diagram/state_item.h diagram/state_item.cpp
    diagram/edge_item.h diagram/edge_item.cpp
    storage/storage.h storage/storage.cpp
    common/colors.h common/labels.h common/word.h common/word.cpp
    common/transition_table.h common/transition_table.cpp
    simulation_tab/simulation_tab.h simulation_tab/simulation_tab.cpp simulation_tab/simulation_tab.ui
    transformations_tab/transformations_tab.h transformations_tab/transformations_tab.cpp transformations_tab/transformations_tab.ui
    equivalence_tab/equivalence_tab.h equivalence_tab/equivalence_tab.cpp equivalence_tab/equivalence_tab.ui
    tests_tab/battery_spec.h tests_tab/tests_tab.h tests_tab/tests_tab.cpp tests_tab/tests_tab.ui)

target_include_directories(automatapp PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})

target_link_libraries(automatapp PRIVATE automata_core Qt6::Widgets Qt6::Concurrent)
target_compile_options(automatapp PRIVATE -Wall -Wextra -Wpedantic -Wshadow)
