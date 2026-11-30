cmake_minimum_required(VERSION 3.21)
project(CutPro VERSION 1.2 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

# Tìm Qt6 (Widgets + Concurrent)
find_package(Qt6 REQUIRED COMPONENTS Widgets Concurrent)

add_executable(CutPro
    src/main.cpp

    src/core/Types.h
    src/core/PlanEngine.h
    src/core/PlanEngine.cpp
    src/core/SuggestEngine.h
    src/core/SuggestEngine.cpp

    src/model/OrderModel.h
    src/model/OrderModel.cpp
    src/model/JobStore.h
    src/model/JobStore.cpp

    src/ui/MainWindow.h
    src/ui/MainWindow.cpp
    src/ui/ResultDialog.h
    src/ui/ResultDialog.cpp

    src/utils/JsonHelper.h
)

target_include_directories(CutPro PRIVATE src)

target_link_libraries(CutPro PRIVATE
    Qt6::Widgets
    Qt6::Concurrent
)

# Windows: không hiện console khi chạy
if(WIN32)
    set_target_properties(CutPro PROPERTIES WIN32_EXECUTABLE TRUE)
endif()

# Cài đặt
install(TARGETS CutPro RUNTIME DESTINATION bin)
