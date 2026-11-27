set(targetname "MY_GAME_PLS_CHANGE_MY_NAME")
set(file_src_list main.cpp)   # unity build: main.cpp includes the other .cpp files

add_executable(${targetname} ${file_src_list})

target_include_directories(${targetname} PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_include_directories(${targetname} PUBLIC ${INCLUDE_DIRS})
target_link_libraries(${targetname} ${STATIC_LIBS})
# target_link_libraries(${targetname} PRIVATE $<TARGET_NAME_IF_EXISTS:SDL3::SDL3>)
# target_link_libraries(${targetname} PRIVATE $<TARGET_NAME_IF_EXISTS:imgui>)
# target_link_libraries(${targetname} PRIVATE $<TARGET_NAME_IF_EXISTS:SDL3_mixer::SDL3_mixer>)
# target_link_libraries(${targetname} PRIVATE $<TARGET_NAME_IF_EXISTS:SDL3_ttf::SDL3_ttf>)
# target_link_libraries(${targetname} PRIVATE $<TARGET_NAME_IF_EXISTS:box2d::box2d>)
# target_link_libraries(${targetname} PRIVATE $<TARGET_NAME_IF_EXISTS:assimp::assimp>)


message("424242: include dirs:")
foreach(dir ${INCLUDE_DIRS})
    message("\t" ${dir})
endforeach()

message("424242: static libs:")
foreach(lib ${STATIC_LIBS})
    message("\t" ${lib})
endforeach()