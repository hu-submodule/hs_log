/**
 * @file      hs_log.cpp
 * @brief     日志模块源文件
 * @author    huenrong (sgyhy1028@outlook.com)
 * @date      2026-02-07 14:50:51
 *
 * @copyright Copyright (c) 2026 huenrong
 *
 */

#include <iostream>
#include <filesystem>
#include <sstream>
#include <iomanip>

#include "hs_log.hpp"
#include "spdlog/async.h"
#include "spdlog/details/log_msg.h"
#include "spdlog/pattern_formatter.h"
#include "spdlog/sinks/stdout_color_sinks.h"
#include "spdlog/sinks/rotating_file_sink.h"
#include "spdlog/sinks/callback_sink.h"

namespace
{
#define LOG_PATTERN "%^[%Y-%m-%d %H:%M:%S.%e] [%L] [%s:%#] %v%$"

    class HsLogCore
    {
    public:
        /**
         * @brief 获取单例对象
         *
         * @return 对象
         */
        static HsLogCore &get_instance(void)
        {
            static HsLogCore instance;

            return instance;
        }

        void init(const std::string &file_name, const size_t file_max_size, const size_t file_max_count,
                  const hs_log::log_full_cb &full_cb = nullptr, const hs_log::log_output_cb &output_cb = nullptr)
        {
            m_file_name_base = std::filesystem::path(file_name).parent_path().string() + "/" +
                               std::filesystem::path(file_name).stem().string();
            m_file_name_suffix = std::filesystem::path(file_name).extension().string();
            m_file_max_size = file_max_size;
            m_file_max_count = file_max_count;
            m_log_full_cb = full_cb;
            m_log_output_cb = output_cb;

            spdlog::init_thread_pool(8192, 1);

            // 标准控制台输出
            auto stdout_sink = std::make_shared<spdlog::sinks::stdout_color_sink_mt>();

            spdlog::file_event_handlers handlers;
            handlers.before_open = [](const spdlog::filename_t &filename)
            {
                auto &self = HsLogCore::get_instance();
                // 这里等日志初始化完成后，才检查日志文件是否已满，避免初始化时日志文件已满，立即触发回调
                if ((self.m_full_logger != nullptr) && (self.m_log_full_cb != nullptr) && (self.log_is_full()))
                {
                    self.m_log_full_cb();
                }
            };

            // 滚动文件输出
            auto rotating_sink = std::make_shared<spdlog::sinks::rotating_file_sink_mt>(file_name, file_max_size,
                                                                                        file_max_count, false,
                                                                                        handlers);

            // 回调输出
            std::shared_ptr<spdlog::sinks::callback_sink_mt> callback_sink;
            if (m_log_output_cb != nullptr)
            {
                m_formatter = std::make_unique<spdlog::pattern_formatter>(LOG_PATTERN);

                callback_sink = std::make_shared<spdlog::sinks::callback_sink_mt>(
                    [](const spdlog::details::log_msg &msg)
                    {
                        auto &self = HsLogCore::get_instance();
                        if ((self.m_log_output_cb == nullptr) || (self.m_formatter == nullptr))
                        {
                            return;
                        }

                        std::string log_time = self.format_time(msg.time);
                        std::string log_level = spdlog::level::to_short_c_str(msg.level);
                        std::string log_file = hs_basename(msg.source.filename);
                        int log_line = msg.source.line;
                        std::string log_func = msg.source.funcname ? msg.source.funcname : "";
                        std::string log_content(msg.payload.data(), msg.payload.size());

                        spdlog::memory_buf_t log_buf;
                        self.m_formatter->format(msg, log_buf);
                        std::string log_formatted = fmt::to_string(log_buf);

                        self.m_log_output_cb(log_time, log_level, log_file, log_line, log_func, log_content,
                                             log_formatted);
                    });
            }

            // 基础日志器: 标准控制台输出 + 滚动文件输出
            std::vector<spdlog::sink_ptr> basic_sinks{stdout_sink, rotating_sink};
            m_basic_logger = std::make_shared<spdlog::async_logger>("basic_logger", basic_sinks.begin(),
                                                                    basic_sinks.end(), spdlog::thread_pool(),
                                                                    spdlog::async_overflow_policy::block);
            m_basic_logger->set_level(spdlog::level::trace);
            m_basic_logger->set_pattern(LOG_PATTERN);

            // 完整日志器: 标准控制台输出 + 滚动文件输出 + 回调输出
            std::vector<spdlog::sink_ptr> full_sinks{stdout_sink, rotating_sink};
            if (callback_sink != nullptr)
            {
                full_sinks.push_back(callback_sink);
            }
            m_full_logger = std::make_shared<spdlog::async_logger>("full_logger", full_sinks.begin(), full_sinks.end(),
                                                                   spdlog::thread_pool(),
                                                                   spdlog::async_overflow_policy::block);
            m_full_logger->set_level(spdlog::level::trace);
            m_full_logger->set_pattern(LOG_PATTERN);

            // 设置默认日志器
            spdlog::set_default_logger(m_basic_logger);

            // 当触发err或更严重的错误时立刻刷新日志
            spdlog::flush_on(spdlog::level::err);

            // 每隔3秒刷新一次日志
            spdlog::flush_every(std::chrono::seconds(3));
        }

        std::shared_ptr<spdlog::logger> &basic()
        {
            return m_basic_logger;
        }

        std::shared_ptr<spdlog::logger> &full()
        {
            return m_full_logger;
        }

        bool has_history_log(void)
        {
            return std::filesystem::exists(calc_filename(1));
        }

        void rotate_now(void)
        {
            for (auto &sink : m_basic_logger->sinks())
            {
                auto rotating_sink = std::dynamic_pointer_cast<spdlog::sinks::rotating_file_sink_mt>(sink);
                if (rotating_sink)
                {
                    rotating_sink->rotate_now();
                }
            }
        }

        void delete_history_log(void)
        {
            for (uint8_t i = 1; i <= m_file_max_count; i++)
            {
                std::error_code ec;
                std::filesystem::remove(calc_filename(i), ec);
            }
        }

    private:
        std::unique_ptr<spdlog::formatter> m_formatter = nullptr;
        std::shared_ptr<spdlog::logger> m_basic_logger = nullptr;
        std::shared_ptr<spdlog::logger> m_full_logger = nullptr;
        std::string m_file_name_base = "";   // 文件名基础(不含后缀)
        std::string m_file_name_suffix = ""; // 文件名后缀
        size_t m_file_max_size = 0;          // 文件最大容量（单位：字节）
        size_t m_file_max_count = 0;         // 文件最大数量（历史文件数量，不包含当前正在写入的文件）
        hs_log::log_full_cb m_log_full_cb = nullptr;
        hs_log::log_output_cb m_log_output_cb = nullptr;

        /**
         * @brief 构造函数
         */
        HsLogCore() = default;

        /**
         * @brief 计算回滚日志文件名
         *
         * @param[in] index: 文件名索引
         *
         * @return 文件名
         */
        inline std::string calc_filename(const uint8_t index)
        {
            return m_file_name_base + "." + std::to_string(index) + m_file_name_suffix;
        }

        /**
         * @brief 日志是否已满
         *
         * @note 内部仅简单判断文件数量，不判断文件大小
         *
         * @return true : 已满
         * @return false: 未满
         */
        bool log_is_full(void)
        {
            for (uint8_t i = 1; i <= m_file_max_count; i++)
            {
                if (!std::filesystem::exists(calc_filename(i)))
                {
                    return false;
                }
            }

            return true;
        }

        /**
         * @brief 格式化时间
         *
         * @param[in] tp: 时间点
         *
         * @return 格式化后的时间字符串(YYYY-MM-DD HH:MM:SS.SSS)
         */
        std::string format_time(const std::chrono::system_clock::time_point &tp)
        {
            auto t = std::chrono::system_clock::to_time_t(tp);
            auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(tp.time_since_epoch()) % 1000;

            std::tm tm{};
            localtime_r(&t, &tm);

            std::ostringstream oss;
            oss << std::put_time(&tm, "%Y-%m-%d %H:%M:%S") << '.' << std::setw(3) << std::setfill('0') << ms.count();

            return oss.str();
        }

        /**
         * @brief 获取文件名
         *
         * @param[in] path: 文件路径
         *
         * @return 成功: 文件名
         * @return 失败: 空字符串
         */
        static inline const char *hs_basename(const char *path)
        {
            if (path == nullptr)
            {
                return "";
            }

            // support both '/' and '\'
            const char *slash = std::strrchr(path, '/');
            const char *backslash = std::strrchr(path, '\\');

            const char *pos = slash > backslash ? slash : backslash;

            return pos ? pos + 1 : path;
        }
    };
}

namespace hs_log
{
    void init(const std::string &file_name, const size_t file_max_size, const size_t file_max_count,
              const log_full_cb &full_cb, const log_output_cb &output_cb)
    {
        HsLogCore::get_instance().init(file_name, file_max_size, file_max_count, full_cb, output_cb);
    }

    std::shared_ptr<spdlog::logger> &basic()
    {
        return HsLogCore::get_instance().basic();
    }

    std::shared_ptr<spdlog::logger> &full()
    {
        return HsLogCore::get_instance().full();
    }

    bool has_history_log(void)
    {
        return HsLogCore::get_instance().has_history_log();
    }

    void rotate_now(void)
    {
        HsLogCore::get_instance().rotate_now();
    }

    void delete_history_log(void)
    {
        HsLogCore::get_instance().delete_history_log();
    }
}
