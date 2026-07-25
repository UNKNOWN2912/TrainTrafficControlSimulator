
include_directories("imgui/")

file(GLOB sources 
    "*.cpp",
    )

add_subdirectory(Vendor/freetype)
    

add_executable(TrainTrafficControl ${sources}) 
target_link_libraries(TrainTrafficControl Engine)
    
    
set_target_properties(TrainTrafficControl PROPERTIES VS_DEBUGGER_WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}")

 add_custom_target(RunEveryTime ALL
     COMMAND "${CMAKE_CURRENT_LIST_DIR}/Shaders/compile.sh"
     COMMENT "Executing my mandatory post-make task..."
 )
