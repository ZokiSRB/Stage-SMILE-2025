cmake_minimum_required(VERSION 3.23)
add_executable(evl_sigdebug evl_sigdebug.c)
target_link_libraries(evl_sigdebug PUBLIC evl)
install(TARGETS evl_sigdebug DESTINATION "bin")
