#include "DllList.h"

#include <fstream>
#include <sstream>

namespace config {
namespace {

constexpr char kDefaultList[] = "Assembly-CSharp,UnityEngine.CoreModule";

std::vector<std::string> ParseList(std::istream& input) {
    std::vector<std::string> names;
    std::string item;
    while (std::getline(input, item, ',')) {
        // 兼容原有配置：只去掉末尾空白，保留顺序和重复项。
        const auto end = item.find_last_not_of(" \n\r\t");
        if (end == std::string::npos) continue;
        item.erase(end + 1);
        names.push_back(item);
    }
    return names;
}

}  // namespace

std::vector<std::string> LoadDllList(const std::string& path) {
    std::ifstream input(path);
    auto names = ParseList(input);
    if (!names.empty()) return names;

    input.close();
    std::ofstream output(path);
    if (output) output << kDefaultList;

    std::istringstream defaults(kDefaultList);
    return ParseList(defaults);
}

}  // namespace config
