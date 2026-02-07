cmake_minimum_required(VERSION 3.10)

# 检查宏是否存在
if(NOT DEFINED HS_SPDLOG_INCLUDE_DIR)
    message(FATAL_ERROR "HS_SPDLOG_INCLUDE_DIR not defined! Please define it in the top-level CMakeLists.txt")
endif()

# 定义静态库
add_library(hs_log STATIC hs_log.c)

# 指定需要链接的库
target_link_libraries(hs_log PUBLIC rt)

# 添加头文件搜索路径
target_include_directories(hs_log PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_include_directories(hs_log PUBLIC ${HS_SPDLOG_INCLUDE_DIR})
