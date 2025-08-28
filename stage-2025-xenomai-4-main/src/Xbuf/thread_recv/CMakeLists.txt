cmake_minimum_required(VERSION 3.23)
add_executable(evl_receive evl_receive.c)
target_link_libraries(evl_receive PUBLIC evl)
install(TARGETS evl_receive DESTINATION "bin")
