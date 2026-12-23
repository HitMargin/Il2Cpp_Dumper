# Il2Cpp_Dumper
Complete Il2Cpp Dumper using [BNM] [Android] [Hook]

使用时用ndk-build构建，需要更改unity版本号来适配需要dump的游戏（GlobalSettings） 2021.2.x版以前的不支持

BNM-Android : https://github.com/ByNameModding/BNM-Android

使用了[Dobby] Hook : https://github.com/jmpews/Dobby

# 加密的游戏不支持

## 持续集成

[GitHub Actions CI](.github/workflows/ci.yml) 在推送到 `main` 或提交、更新 Pull Request 时自动运行。工作流进入默认分支后，也可在 **Actions → CI → Run workflow** 手动触发。无需配置额外的 Secrets。

- **工作流与提交检查**运行检查脚本的回归测试，用 actionlint 校验工作流，并执行 `git diff --check` 检查多余空白和残留的合并冲突标记。脚本按被检查提交中的 `.gitignore` 规则拒绝新增或修改被忽略的文件，允许删除历史产物。每次推送独立比较推送前后的版本。连续推送时，后续运行可以取消旧的 C++ 和 Android 构建。PR 比较合并结果和目标分支。手动运行或首次创建分支时检查最近一次提交。
- **Ubuntu 24.04**：用 GCC、Clang 分别在 Debug、Release 下运行配置读写（`DllListTest`）和 C# 文本格式化（`CSharpTest`）回归测试。两种模式均启用断言，单项测试超时为 60 秒。
- **Android NDK**：为 `arm64-v8a`（API 23）交叉编译并链接这两个测试。不在设备上运行，不构建或发布应用和动态库。

### 本地运行测试

在仓库根目录执行 `python3 .github/scripts/check_changes.py` 检查最近一次提交，或运行 `BASE_SHA=HEAD~2 python3 .github/scripts/check_changes.py` 比较最近两次提交的累计变化。浅克隆缺少最近一次提交的父提交时，先执行 `git fetch --deepen=1` 再重试。

运行 `python3 .github/scripts/test_check_changes.py -v` 可在临时 Git 仓库中验证提交检查脚本。安装 actionlint v1.7.9 后运行 `actionlint` 可校验工作流。

C++ 测试需要 CMake 3.20+ 和支持 C++20 的 GCC 或 Clang。将下面的 `Debug` 改为 `Release` 即可检查优化构建。

```sh
cmake -S app/src/test/cpp -B build/host -DCMAKE_BUILD_TYPE=Debug
cmake --build build/host --parallel 2
ctest --test-dir build/host --output-on-failure --no-tests=error --timeout 60
```

在 Termux 中，如果仓库位于共享存储，请把以上三处 `build/host` 都换成 `"$HOME/build/il2cpp-tests"`，以便运行测试程序。
