#pragma once

#include <string>
#include <vector>

namespace config {

// 文件缺失或列表为空时，尝试写入默认配置并返回默认列表。
std::vector<std::string> LoadDllList(const std::string& path);

}  // namespace config
