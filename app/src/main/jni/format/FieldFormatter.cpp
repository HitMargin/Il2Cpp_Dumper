#include "CSharp.h"
#include "../il2cpp-tabledefs.h"

namespace csharp {

std::string FieldModifiers(std::uint16_t attrs) {
    std::string modifiers;
    if (attrs & FIELD_ATTRIBUTE_PUBLIC) modifiers = "public ";
    else if (attrs & FIELD_ATTRIBUTE_PRIVATE) modifiers = "private ";
    else if (attrs & FIELD_ATTRIBUTE_FAMILY) modifiers = "protected ";
    else if (attrs & FIELD_ATTRIBUTE_ASSEMBLY) modifiers = "internal ";
    else modifiers = "private ";

    if (attrs & FIELD_ATTRIBUTE_LITERAL) modifiers += "const ";
    if (attrs & FIELD_ATTRIBUTE_INIT_ONLY) modifiers += "readonly ";
    if (attrs & FIELD_ATTRIBUTE_STATIC) modifiers += "static ";
    if (attrs & FIELD_ATTRIBUTE_NOT_SERIALIZED) modifiers += "[NonSerialized] ";
    return modifiers;
}

std::optional<std::string_view> PropertyName(std::string_view fieldName) {
    const auto begin = fieldName.find('<');
    const auto end = fieldName.find('>');
    if (begin != std::string_view::npos && end != std::string_view::npos) {
        if (end > begin + 1) return fieldName.substr(begin + 1, end - begin - 1);
        return fieldName;
    }
    if (fieldName.find("k__BackingField") != std::string_view::npos) return fieldName;
    return std::nullopt;
}

}  // namespace csharp
