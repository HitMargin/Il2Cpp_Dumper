#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <string_view>

// 仅处理文本和标志值，不依赖 JNI、BNM 或文件系统。
namespace csharp {

std::string ShortTypeName(const std::string& fullName);
std::string EnumBaseName(const std::string& name);
std::string TypePrefix(std::uint32_t flags, bool valueType);
std::string EnumPrefix(std::uint32_t flags, bool nested);

std::string FieldModifiers(std::uint16_t attrs);
std::optional<std::string_view> PropertyName(std::string_view fieldName);

std::string Parameter(std::uint16_t attrs, bool byRef, const std::string& type,
                      const std::string& name);
std::string MethodSignature(std::uint16_t flags, bool byRef, const std::string& returnType,
                            const std::string& name, const std::string& parameters);

}  // namespace csharp
