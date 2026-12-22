#include "CSharp.h"
#include "../il2cpp-tabledefs.h"

namespace csharp {
namespace {

std::string MethodModifiers(std::uint16_t flags) {
    std::string modifiers;
    switch (flags & METHOD_ATTRIBUTE_MEMBER_ACCESS_MASK) {
        case METHOD_ATTRIBUTE_PRIVATE: modifiers = "private "; break;
        case METHOD_ATTRIBUTE_PUBLIC: modifiers = "public "; break;
        case METHOD_ATTRIBUTE_FAMILY: modifiers = "protected "; break;
        case METHOD_ATTRIBUTE_ASSEM:
        case METHOD_ATTRIBUTE_FAM_AND_ASSEM: modifiers = "internal "; break;
        case METHOD_ATTRIBUTE_FAM_OR_ASSEM: modifiers = "protected internal "; break;
    }

    const auto slot = flags & METHOD_ATTRIBUTE_VTABLE_LAYOUT_MASK;
    if (flags & METHOD_ATTRIBUTE_STATIC) modifiers += "static ";
    if (flags & METHOD_ATTRIBUTE_ABSTRACT) {
        modifiers += "abstract ";
        if (slot == METHOD_ATTRIBUTE_REUSE_SLOT) modifiers += "override ";
    } else if (flags & METHOD_ATTRIBUTE_FINAL) {
        if (slot == METHOD_ATTRIBUTE_REUSE_SLOT) modifiers += "sealed override ";
    } else if (flags & METHOD_ATTRIBUTE_VIRTUAL) {
        modifiers += slot == METHOD_ATTRIBUTE_NEW_SLOT ? "virtual " : "override ";
    }
    if (flags & METHOD_ATTRIBUTE_FINAL) modifiers += "sealed ";
    if (flags & METHOD_ATTRIBUTE_HIDE_BY_SIG) modifiers += "new ";
    if (flags & METHOD_ATTRIBUTE_PINVOKE_IMPL) modifiers += "extern ";
    return modifiers;
}

}  // namespace

std::string Parameter(std::uint16_t attrs, bool byRef, const std::string& type,
                      const std::string& name) {
    const bool in = attrs & PARAM_ATTRIBUTE_IN;
    const bool out = attrs & PARAM_ATTRIBUTE_OUT;
    std::string prefix;
    if (byRef) {
        if (out && !in) prefix = "out ";
        else if (in && !out) prefix = "in ";
        else prefix = "ref ";
    } else if (out) {
        prefix = "[Out] ";
    } else if (in) {
        prefix = "[In] ";
    }
    return prefix + type + " " + name;
}

std::string MethodSignature(std::uint16_t flags, bool byRef, const std::string& returnType,
                            const std::string& name, const std::string& parameters) {
    return MethodModifiers(flags) + (byRef ? "ref " : "") + returnType + " " + name
           + "(" + parameters + ")";
}

}  // namespace csharp
