cmake_minimum_required(VERSION 3.16)
project(BalancedTreeEmployeeIndex LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Core independent data structure implementations
set(ADS_CORE_SOURCES
    src/AVLTree.cpp
    src/RedBlackTree.cpp
    src/HashTable.cpp
    src/BST.cpp
    src/Queue.cpp
    src/LinkedList.cpp
)

add_library(ads_core STATIC ${ADS_CORE_SOURCES})
target_include_directories(ads_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)

if(MSVC)
    target_compile_options(ads_core PRIVATE /W4)
else()
    target_compile_options(ads_core PRIVATE -Wall -Wextra -Wpedantic)
endif()

# Standalone backend HTTP server executable
add_executable(employee_ads_server
    src/main.cpp
    src/EmployeeManager.cpp
    src/ApiServer.cpp
)
target_link_libraries(employee_ads_server PRIVATE ads_core)

find_package(Threads REQUIRED)
target_link_libraries(employee_ads_server PRIVATE Threads::Threads)

if(WIN32)
    target_link_libraries(employee_ads_server PRIVATE ws2_32)
endif()

# Standalone unit test executable (tests AVL, Red-Black, Hash Table, Queue, Linked List)
enable_testing()
add_executable(test_trees tests/test_trees.cpp)
target_link_libraries(test_trees PRIVATE ads_core)
add_test(NAME TreeAndStructureTests COMMAND test_trees)
