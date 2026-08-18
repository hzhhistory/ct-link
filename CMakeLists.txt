cmake_minimum_required(VERSION 3.1.2)
if(VER STREQUAL luck)

set(CMAKE_C_COMPILER "/home/ubuntu/luckfox-pico/tools/linux/toolchain/arm-rockchip830-linux-uclibcgnueabihf/bin/arm-rockchip830-linux-uclibcgnueabihf-gcc")
set(CMAKE_CXX_COMPILER "/home/ubuntu/luckfox-pico/tools/linux/toolchain/arm-rockchip830-linux-uclibcgnueabihf/bin/arm-rockchip830-linux-uclibcgnueabihf-g++")

endif()

project(con_argen)

find_package(Threads REQUIRED)
include_directories(.)

if(NOT CMAKE_BUILD_TYPE)
SET(CMAKE_BUILD_TYPE "Debug")
endif()
SET(CMAKE_C_FLAGS_DEBUG "$ENV{CFLAGS} -O0 -Wall -g -ggdb")
SET(CMAKE_C_FLAGS_RELEASE "$ENV{CFLAGS} -O3 -Wall")
add_subdirectory(con_pack)
add_subdirectory(CT_Message)
add_subdirectory(one-message/src om.out)
add_subdirectory(example)
add_executable(pub udp_pub.c)
add_executable(sub udp_sub.c)
target_include_directories(sub
                            PUBLIC
                            ${CMAKE_CURRENT_SOURCE_DIR})   


target_include_directories(pub
                            PUBLIC
                            ${CMAKE_CURRENT_SOURCE_DIR})                               
target_link_libraries(sub PRIVATE
                            con_pack
                            ct_message
                            OneMessage
                            Threads::Threads)

target_link_libraries(pub PRIVATE
                            con_pack
                            ct_message
                            OneMessage
                            Threads::Threads)