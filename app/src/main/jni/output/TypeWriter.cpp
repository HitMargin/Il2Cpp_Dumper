#include "TypeWriter.h"
#include "../format/CSharp.h"

#include <BNM/Class.hpp>
#include <BNM/FieldBase.hpp>
#include <ostream>
#include <string_view>

namespace output {
namespace {

std::string EnumBaseType(const BNM::Class& type) {
    if (!type) return "int";
    for (const auto& field : type.GetFields()) {
        const auto* info = field.GetInfo();
        if (info && std::string_view(info->name) == "value__") {
            return csharp::EnumBaseName(TypeName(BNM::Class(info->type)));
        }
    }
    return "int";
}

}  // namespace

std::string TypeName(const BNM::Class& type) {
    return type ? csharp::ShortTypeName(type.str()) : "unknown";
}

void WriteTypeHeader(std::ostream& out, const BNM::Class& type, const std::string& indent,
                     bool nested, bool valueType) {
    const auto* clazz = type.GetClass();
    if (clazz->enumtype) {
        out << indent << csharp::EnumPrefix(clazz->flags, nested) << clazz->name
            << " : " << EnumBaseType(type);
    } else {
        out << indent << csharp::TypePrefix(clazz->flags, valueType) << clazz->name;
        const auto parent = type.GetParent();
        if (parent) out << " : " << TypeName(parent);
    }
    out << std::endl << indent << "{" << std::endl;
}

void WriteFields(std::ostream& out, const BNM::Class& type, const std::string& indent) {
    out << indent << "// Fields" << std::endl;
    const auto* clazz = type.GetClass();
    for (const auto& field : type.GetFields()) {
        const auto* info = field.GetInfo();
        if (!info || info->parent != clazz) continue;

        const BNM::Class fieldClass(info->type);
        const auto typeName = TypeName(fieldClass);
        const auto modifiers = csharp::FieldModifiers(info->type->attrs);
        const auto property = csharp::PropertyName(info->name);
        if (property) {
            out << indent << "// " << modifiers << typeName << " " << *property
                << " { get; set; }" << std::endl;
        }

        // 保留旧版输出：属性的后备字段始终使用声明类型。
        out << indent << modifiers;
        if (!property && fieldClass.GetClass()->enumtype) {
            out << EnumBaseType(fieldClass) << " " << info->name << "; // enum: " << typeName << ", 0x";
        } else {
            out << typeName << " " << info->name << "; // 0x";
        }
        out << std::hex << field.GetOffset() << std::endl;
    }
}

}  // namespace output
