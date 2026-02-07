# hs_log

## 介绍

- 该模块是基于[ splog 库](https://github.com/gabime/spdlog)封装的日志模块
- 编写时 spdlog 版本为 1.17.0

## 使用说明

- 具体使用方式参考[示例代码](https://github.com/hu-submodule-demo/hs_log_demo)
- 编译时需要添加`-pthread`选项
- 使用了 C++17 特性，编译时需要添加`-std=c++17`选项
- 该模块依赖于`spdlog`库，需要在外部包含`spdlog`库源码。若使用 CMake 编译，还需要通过`HS_SPDLOG_INCLUDE_DIR`宏指定`spdlog`库源码路径
