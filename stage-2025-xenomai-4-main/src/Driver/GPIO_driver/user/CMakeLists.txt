cmake_minimum_required(VERSION 3.23)
add_executable(evl_user evl_user.c)
target_link_libraries(evl_user PUBLIC evl)
install(TARGETS evl_user DESTINATION "bin")
