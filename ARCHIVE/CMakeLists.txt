cmake_minimum_required(VERSION 3.20)
project(truck_platooning_simulation LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(WIN32)
  message(FATAL_ERROR "Build the POSIX socket simulation in WSL or Linux.")
endif()

find_package(nlohmann_json 3.2.0 REQUIRED)

add_library(platoon_join
  src/use_cases/join_platoon/join_simulation.cpp
  src/communication/transport/posix_udp/udp_socket.cpp
  src/communication/v2v/v2v_protocol.cpp
  src/domain/vehicle.hpp
)
target_include_directories(platoon_join PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_link_libraries(platoon_join PUBLIC nlohmann_json::nlohmann_json)
target_compile_options(platoon_join PRIVATE -Wall -Wextra -Wpedantic)

add_executable(join_simulation src/execution/sequential/main.cpp)
target_link_libraries(join_simulation PRIVATE platoon_join)

enable_testing()
add_executable(join_scenario_tests
  tests/integration/UC01_Join_Platoon/join_scenario_test.cpp
)
target_link_libraries(join_scenario_tests PRIVATE platoon_join)
add_test(NAME UC01_Join_scenarios COMMAND join_scenario_tests)

add_executable(v2v_protocol_tests
  tests/unit/communication/v2v_protocol_test.cpp
)
target_link_libraries(v2v_protocol_tests PRIVATE platoon_join)
add_test(NAME V2V_protocol_validation COMMAND v2v_protocol_tests)
