cmake_minimum_required(VERSION 3.20.0)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_BUILD_TYPE Debug)

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_SOURCE_DIR})
project(TrainTrafficControl)

include_directories("imgui/")

file(GLOB sources 
    "*.cpp",
    )

add_subdirectory(core-engine)
include_directories("core-engine/")
include_directories("core-engine/Vendor/glm/")
    

add_executable(TrainTrafficControl ${sources}) 
target_link_libraries(TrainTrafficControl engine-core)
    
    
set_target_properties(TrainTrafficControl PROPERTIES VS_DEBUGGER_WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}")

 add_custom_target(RunEveryTime ALL
     COMMAND "${CMAKE_CURRENT_LIST_DIR}/Shaders/compile.sh"
     COMMENT "Executing my mandatory post-make task..."
 )
