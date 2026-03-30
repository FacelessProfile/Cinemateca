cmake_minimum_required(VERSION 3.10)
project(FilmLibrary)

set(CMAKE_CXX_STANDARD 17)

# Пути к ImGui
set(IMGUI_DIR ${CMAKE_CURRENT_SOURCE_DIR}/third_party/imgui)
set(IMGUI_SOURCES
    ${IMGUI_DIR}/imgui.cpp
    ${IMGUI_DIR}/imgui_draw.cpp
    ${IMGUI_DIR}/imgui_widgets.cpp
    ${IMGUI_DIR}/imgui_tables.cpp
    ${IMGUI_DIR}/backends/imgui_impl_sdl2.cpp
    ${IMGUI_DIR}/backends/imgui_impl_opengl3.cpp
)

# Поиск библиотек
find_package(SDL2 REQUIRED)
find_package(OpenGL REQUIRED)
find_package(OpenSSL REQUIRED)
find_package(Threads REQUIRED)
find_package(nlohmann_json REQUIRED)

if(EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/third_party/httplib/httplib.h)
    include_directories(${CMAKE_CURRENT_SOURCE_DIR}/third_party/httplib)
endif()

add_executable(film_app 
    src/main.cpp 
    src/parser.cpp 
    src/csv_handler.cpp
    src/tree.cpp
    src/httplib_wrapper.cpp    
    ${IMGUI_SOURCES}
)

target_include_directories(film_app PRIVATE 
    src 
    ${IMGUI_DIR} 
    ${IMGUI_DIR}/backends
    ${SDL2_INCLUDE_DIRS}
)

target_link_libraries(film_app PRIVATE 
    ${SDL2_LIBRARIES} 
    OpenGL::GL 
    OpenSSL::SSL 
    OpenSSL::Crypto
    Threads::Threads
    nlohmann_json::nlohmann_json
    cpp-httplib  # 
)

# Копирование данных
file(COPY ${CMAKE_CURRENT_SOURCE_DIR}/data DESTINATION ${CMAKE_BINARY_DIR})

