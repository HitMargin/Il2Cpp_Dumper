# Il2Cpp_Dumper
Complete Il2Cpp Dumper using [BNM]

## 持续集成

[GitHub Actions CI](.github/workflows/ci.yml) 在推送到 `main` 或提交、更新 Pull Request 时自动运行。工作流进入默认分支后，也可在 **Actions → CI → Run workflow** 手动触发。无需配置额外的 Secrets。

- **Ubuntu 24.04**：分别使用 GCC、Clang 编译并运行配置读写（`DllListTest`）和 C# 文本格式化（`CSharpTest`）回归测试。
- **Android NDK**：为 `arm64-v8a`（API 23）交叉编译并链接这两个测试。不在设备上运行，不构建或发布应用和动态库。

### 本地运行测试

需要 CMake 3.20+ 和支持 C++20 的 GCC 或 Clang。在仓库根目录执行：

```sh
cmake -S app/src/test/cpp -B build/host -DCMAKE_BUILD_TYPE=Debug
cmake --build build/host --parallel 2
ctest --test-dir build/host --output-on-failure --no-tests=error
```

在 Termux 中，如果仓库位于共享存储，请把以上三处 `build/host` 都换成 `"$HOME/build/il2cpp-tests"`，以便运行测试程序。
