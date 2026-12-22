#include "CSharp.h"
#include "../il2cpp-tabledefs.h"

namespace csharp {
namespace {

// 沿用旧版的匹配顺序，嵌套枚举优先使用嵌套类型的访问标志。
std::string Access(std::uint32_t flags, bool nestedEnum) {
    if (!nestedEnum) {
        if (flags & TYPE_ATTRIBUTE_PUBLIC) return "public";
        if (flags & TYPE_ATTRIBUTE_NOT_PUBLIC) return "private";
    }
    if (flags & TYPE_ATTRIBUTE_NESTED_PUBLIC) return "public";
    if (flags & TYPE_ATTRIBUTE_NESTED_PRIVATE) return "private";
    if (flags & TYPE_ATTRIBUTE_NESTED_FAMILY) return "protected";
    if (flags & TYPE_ATTRIBUTE_NESTED_ASSEMBLY) return "internal";
    if (flags & TYPE_ATTRIBUTE_NESTED_FAM_AND_ASSEM) return "protected internal";
    if (flags & TYPE_ATTRIBUTE_NESTED_FAM_OR_ASSEM) return "protected internal";
    return "private";
}

}  // namespace

std::string ShortTypeName(const std::string& fullName) {
    const auto pos = fullName.find_last_of(':');
    return pos == std::string::npos ? fullName : fullName.substr(pos + 1);
}

std::string EnumBaseName(const std::string& name) {
    if (name == "Int32") return "int";
    if (name == "Byte") return "byte";
    if (name == "SByte") return "sbyte";
    if (name == "Int16") return "short";
    if (name == "UInt16") return "ushort";
    if (name == "UInt32") return "uint";
    if (name == "Int64") return "long";
    if (name == "UInt64") return "ulong";
    return name;
}

std::string TypePrefix(std::uint32_t flags, bool valueType) {
    std::string prefix = Access(flags, false);
    const bool abstract = flags & TYPE_ATTRIBUTE_ABSTRACT;
    const bool sealed = flags & TYPE_ATTRIBUTE_SEALED;
    if (abstract && sealed) prefix += " static";
    else if (abstract) prefix += " abstract";
    else if (sealed && !valueType) prefix += " sealed";

    if (flags & TYPE_ATTRIBUTE_INTERFACE) return prefix + " interface ";
    return prefix + (valueType ? " struct " : " class ");
}

std::string EnumPrefix(std::uint32_t flags, bool nested) {
    return Access(flags, nested) + " enum ";
}

}  // namespace csharp
