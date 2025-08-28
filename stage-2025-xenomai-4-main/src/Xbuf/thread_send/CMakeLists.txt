cmake_minimum_required(VERSION 3.23)
add_executable(evl_send evl_send.c)
target_link_libraries(evl_send PUBLIC evl)
install(TARGETS evl_send DESTINATION "bin")
