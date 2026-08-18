add_library(ct_message)

target_sources(ct_message PRIVATE
                ${CMAKE_CURRENT_SOURCE_DIR}/ctl_msg.c)




target_include_directories(ct_message
                            PUBLIC
                            ${CMAKE_CURRENT_SOURCE_DIR})   



message(STATUS "CMAKE_BUILD_TYPE = ${CMAKE_BUILD_TYPE}")

target_link_libraries(ct_message PRIVATE
                            con_pack
                            OneMessage)