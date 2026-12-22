#pragma once

#include <string>

namespace storage {

// 创建当前进程的输出目录；失败时记录日志，仍返回原定路径。
std::string PrepareOutputDirectory();

}  // namespace storage
