#include "config/DllList.h"

#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>

namespace {

std::string ReadFile(const std::string& path) {
    std::ifstream input(path);
    assert(input);
    return {std::istreambuf_iterator<char>(input), std::istreambuf_iterator<char>()};
}

}  // namespace

int main() {
    char dir[] = "./dll-list-test-XXXXXX";
    if (!mkdtemp(dir)) return 1;
    const std::string path = std::string(dir) + "/list.txt";
    const std::vector<std::string> defaults{"Assembly-CSharp", "UnityEngine.CoreModule"};
    const std::string defaultText = "Assembly-CSharp,UnityEngine.CoreModule";

    // 文件缺失、空文件和仅含分隔符或空白的配置都应写入同一份默认值。
    assert(config::LoadDllList(path) == defaults);
    assert(ReadFile(path) == defaultText);
    for (const char* empty : {"", ", ,\r\n,\t,"}) {
        std::ofstream(path) << empty;
        assert(config::LoadDllList(path) == defaults);
        assert(ReadFile(path) == defaultText);
    }

    // 自定义列表不应被重写；兼容旧版本的空白、重复项和顺序规则。
    const std::string custom = "One \t,, Two\r\n,One,Three,";
    std::ofstream(path) << custom;
    const std::vector<std::string> expected{"One", " Two", "One", "Three"};
    assert(config::LoadDllList(path) == expected);
    assert(ReadFile(path) == custom);
    assert(config::LoadDllList(path + "/missing") == defaults);

    if (std::remove(path.c_str()) != 0 || std::remove(dir) != 0) return 1;
    return 0;
}
