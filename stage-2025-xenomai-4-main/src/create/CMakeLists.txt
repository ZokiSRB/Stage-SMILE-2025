cmake_minimum_required(VERSION 3.23)
add_executable(evl_create evl_create.c)
target_link_libraries(evl_create PUBLIC evl)
install(TARGETS evl_create DESTINATION "bin")
