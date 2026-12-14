cmake_minimum_required(VERSION 3.16)
project(BusScheduleWeb LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

# Ищем SQLite (мы его установили через vcpkg)
find_package(SQLite3 REQUIRED)
find_package(Threads REQUIRED)

# Список всех исходников
set(SOURCES
    src/sha256.cpp
    src/database.cpp
    src/userrepository.cpp
    src/datasetrepository.cpp
    src/routerepository.cpp
    src/authservice.cpp
    src/userservice.cpp
    src/datasetservice.cpp
    src/routeservice.cpp
    src/httpserver.cpp
    src/main.cpp
)

add_executable(bus_schedule_server ${SOURCES})

target_include_directories(bus_schedule_server PRIVATE
    ${CMAKE_SOURCE_DIR}/third_party
    ${CMAKE_SOURCE_DIR}/src
)

target_link_libraries(bus_schedule_server PRIVATE
    SQLite::SQLite3
    Threads::Threads
)

# Копируем папку web/ рядом с бинарником при сборке
add_custom_command(TARGET bus_schedule_server POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
            ${CMAKE_SOURCE_DIR}/web
            $<TARGET_FILE_DIR:bus_schedule_server>/web
)