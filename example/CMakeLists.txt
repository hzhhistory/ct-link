if(UNIX)
    add_executable(example_serial serial_transport_example.c)
    target_include_directories(example_serial PRIVATE
                                ${CMAKE_SOURCE_DIR}
                                ${CMAKE_SOURCE_DIR}/con_pack)
    target_link_libraries(example_serial PRIVATE con_pack)

    add_executable(example_udp udp_transport_example.c)
    target_include_directories(example_udp PRIVATE
                                ${CMAKE_SOURCE_DIR}
                                ${CMAKE_SOURCE_DIR}/con_pack)
    target_link_libraries(example_udp PRIVATE con_pack)
else()
    message(STATUS "Skip example_serial/example_udp on non-UNIX platform.")
endif()
