cmake_minimum_required(VERSION 3.23)
add_executable(evl_udp evl_udp.c)
target_link_libraries(evl_udp PUBLIC evl)
install(TARGETS evl_udp DESTINATION "bin")