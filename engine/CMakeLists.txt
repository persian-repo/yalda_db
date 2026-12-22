cmake_minimum_required(VERSION 3.20)

project(yalda_db)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(yalda_db
    main.cpp
    Storage.cpp
)

if(WIN32)
    target_link_libraries(yalda_db PRIVATE ws2_32)
endif()