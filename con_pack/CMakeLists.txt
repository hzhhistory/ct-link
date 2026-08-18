add_library(con_pack)

target_sources(con_pack PRIVATE
                ${CMAKE_CURRENT_SOURCE_DIR}/ctl_packet.c
                ${CMAKE_CURRENT_SOURCE_DIR}/ctl_parser.c
                ${CMAKE_CURRENT_SOURCE_DIR}/ctl_lock.c)

option(CTL_ENABLE_THREADSAFE_UNPACK
       "Enable thread-safe unpack path in heartbeat handling"
       ON)

if(CTL_ENABLE_THREADSAFE_UNPACK)
    set(CTL_HEARTBEAT_USE_THREADSAFE_UNPACK_VALUE 1)
else()
    set(CTL_HEARTBEAT_USE_THREADSAFE_UNPACK_VALUE 0)
endif()

target_compile_definitions(con_pack
                            PUBLIC
                            CTL_HEARTBEAT_USE_THREADSAFE_UNPACK=${CTL_HEARTBEAT_USE_THREADSAFE_UNPACK_VALUE})


target_include_directories(con_pack
                            PUBLIC
                            ${CMAKE_CURRENT_SOURCE_DIR})   

message(STATUS "CMAKE_BUILD_TYPE = ${CMAKE_BUILD_TYPE}")

