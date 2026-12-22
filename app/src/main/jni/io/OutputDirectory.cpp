#include "OutputDirectory.h"

#include <android/log.h>
#include <cerrno>
#include <fstream>
#include <sys/stat.h>

namespace storage {
namespace {

std::string GetProcessName() {
    char name[256]{};
    std::ifstream cmdline("/proc/self/cmdline");
    cmdline.getline(name, sizeof(name), '\0');
    return name;
}

}  // namespace

std::string PrepareOutputDirectory() {
    const std::string dir = "/storage/emulated/0/Android/data/" + GetProcessName() + "/files/dump";
    struct stat st {};
    if (stat(dir.c_str(), &st) != 0 && mkdir(dir.c_str(), 0777) != 0 && errno != EEXIST) {
        __android_log_print(ANDROID_LOG_ERROR, "DUMP", "创建目录失败: %s (%d)", dir.c_str(), errno);
    }
    return dir;
}

}  // namespace storage
