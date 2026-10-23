cmake_minimum_required(VERSION 3.16)
project(cg_coffee_simulation LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

# Todos os .cpp dentro de src/ (exceto main.cpp) formam a biblioteca do motor,
# usada pelo executavel e pelos testes. Rode `cmake ..` de novo ao adicionar arquivos.
file(GLOB_RECURSE ENGINE_SOURCES CONFIGURE_DEPENDS ${CMAKE_SOURCE_DIR}/src/*.cpp)
list(REMOVE_ITEM ENGINE_SOURCES ${CMAKE_SOURCE_DIR}/src/main.cpp)

add_library(engine STATIC ${ENGINE_SOURCES})
target_include_directories(engine PUBLIC ${CMAKE_SOURCE_DIR}/src)
target_compile_options(engine PRIVATE -Wall -Wextra -Wpedantic)

add_executable(coffee src/main.cpp)
target_link_libraries(coffee PRIVATE engine)
target_compile_options(coffee PRIVATE -Wall -Wextra -Wpedantic)

# Testes: `ctest --output-on-failure` dentro de build/.
enable_testing()
file(GLOB TEST_SOURCES CONFIGURE_DEPENDS ${CMAKE_SOURCE_DIR}/tests/*.cpp)
foreach(test_source ${TEST_SOURCES})
  get_filename_component(test_name ${test_source} NAME_WE)
  add_executable(${test_name} ${test_source})
  target_link_libraries(${test_name} PRIVATE engine)
  add_test(NAME ${test_name} COMMAND ${test_name})
endforeach()
