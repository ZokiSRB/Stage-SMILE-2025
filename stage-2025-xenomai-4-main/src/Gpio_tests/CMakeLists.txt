cmake_minimum_required(VERSION 3.23)
add_executable(evl_rpi_gpio evl_rpi_gpio.c)
target_link_libraries(evl_rpi_gpio PUBLIC evl)
install(TARGETS evl_rpi_gpio DESTINATION "bin")
