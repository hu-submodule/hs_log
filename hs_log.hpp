/**
 * @file      hs_log.hpp
 * @brief     日志模块头文件
 * @author    huenrong (sgyhy1028@outlook.com)
 * @date      2026-02-07 14:50:57
 *
 * @copyright Copyright (c) 2026 huenrong
 *
 */

#ifndef __HS_LOG_HPP
#define __HS_LOG_HPP

#include <iostream>
#include <functional>
#include <string>
#ifdef DEBUG
#define SPDLOG_ACTIVE_LEVEL SPDLOG_LEVEL_TRACE
#endif
#include "spdlog/spdlog.h"

namespace hs_log
{
// 基础日志器: 标准控制台输出 + 滚动文件输出
#define HS_LOG_BASIC_DEBUG(...) SPDLOG_LOGGER_DEBUG(hs_log::basic(), __VA_ARGS__)
#define HS_LOG_BASIC_INFO(...)  SPDLOG_LOGGER_INFO(hs_log::basic(), __VA_ARGS__)
#define HS_LOG_BASIC_WARN(...)  SPDLOG_LOGGER_WARN(hs_log::basic(), __VA_ARGS__)
#define HS_LOG_BASIC_ERROR(...) SPDLOG_LOGGER_ERROR(hs_log::basic(), __VA_ARGS__)

// 完整日志器: 标准控制台输出 + 滚动文件输出 + 回调输出
#define HS_LOG_FULL_DEBUG(...) SPDLOG_LOGGER_DEBUG(hs_log::full(), __VA_ARGS__)
#define HS_LOG_FULL_INFO(...)  SPDLOG_LOGGER_INFO(hs_log::full(), __VA_ARGS__)
#define HS_LOG_FULL_WARN(...)  SPDLOG_LOGGER_WARN(hs_log::full(), __VA_ARGS__)
#define HS_LOG_FULL_ERROR(...) SPDLOG_LOGGER_ERROR(hs_log::full(), __VA_ARGS__)

    /**
     * @brief 日志已满回调函数
     */
    using log_full_cb = std::function<void(void)>;

    /**
     * @brief 日志输出回调函数
     *
     * @param[in] log_time     : 日志时间
     * @param[in] log_level    : 日志级别
     * @param[in] log_file     : 日志文件
     * @param[in] log_line     : 日志行号
     * @param[in] log_func     : 日志函数
     * @param[in] log_content  : 日志内容
     * @param[in] log_formatted: 格式化后的日志内容
     */
    using log_output_cb = std::function<void(
        const std::string &log_time, const std::string &log_level, const std::string &log_file, const int &log_line,
        const std::string &log_func, const std::string &log_content, const std::string &log_formatted)>;

    /**
     * @brief 初始化
     *
     * @note 该函数不支持重复调用，否则可能导致未定义行为
     *
     * @param[in] file_name     : 日志文件名称
     * @param[in] file_max_size : 日志文件最大容量（单位：字节）
     * @param[in] file_max_count: 日志文件最大数量（历史文件数量，不包含当前正在写入的文件）
     * @param[in] full_cb       : 日志已满回调函数
     * @param[in] output_cb     : 日志输出回调函数
     */
    void init(const std::string &file_name, const size_t file_max_size, const size_t file_max_count,
              const log_full_cb &full_cb = nullptr, const log_output_cb &output_cb = nullptr);

    /**
     * @brief 获取基础日志记录器对象
     *
     * @note 基础日志器: 标准控制台输出 + 滚动文件输出
     *
     * @return 基础日志记录器对象
     */
    std::shared_ptr<spdlog::logger> &basic();

    /**
     * @brief 获取完整日志记录器对象
     *
     * @note 完整日志器: 标准控制台输出 + 滚动文件输出 + 回调输出
     *
     * @return 完整日志记录器对象
     */
    std::shared_ptr<spdlog::logger> &full();

    /**
     * @brief 是否有历史日志文件
     *
     * @return true : 有
     * @return false: 没有
     */
    bool has_history_log(void);

    /**
     * @brief 触发回滚日志文件
     */
    void rotate_now(void);

    /**
     * @brief 删除历史日志文件
     */
    void delete_history_log(void);
}

#endif // __HS_LOG_HPP
