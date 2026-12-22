#include "format/CSharp.h"
#include "il2cpp-tabledefs.h"

#include <cassert>

int main() {
    using namespace csharp;

    assert(ShortTypeName("System::Int32") == "Int32");
    assert(ShortTypeName("Demo") == "Demo");
    assert(EnumBaseName("Int32") == "int");
    assert(EnumBaseName("UInt64") == "ulong");
    assert(EnumBaseName("Custom") == "Custom");
    assert(TypePrefix(TYPE_ATTRIBUTE_PUBLIC, false) == "public class ");
    assert(TypePrefix(TYPE_ATTRIBUTE_ABSTRACT | TYPE_ATTRIBUTE_SEALED, false) == "private static class ");
    assert(TypePrefix(TYPE_ATTRIBUTE_PUBLIC | TYPE_ATTRIBUTE_SEALED, true) == "public struct ");
    assert(TypePrefix(TYPE_ATTRIBUTE_INTERFACE, false) == "private interface ");
    assert(EnumPrefix(TYPE_ATTRIBUTE_PUBLIC, false) == "public enum ");
    assert(EnumPrefix(TYPE_ATTRIBUTE_NESTED_FAMILY, true) == "protected enum ");

    assert(FieldModifiers(FIELD_ATTRIBUTE_PRIVATE) == "private ");
    assert(FieldModifiers(FIELD_ATTRIBUTE_PUBLIC | FIELD_ATTRIBUTE_INIT_ONLY | FIELD_ATTRIBUTE_STATIC)
           == "public readonly static ");
    assert(FieldModifiers(FIELD_ATTRIBUTE_LITERAL | FIELD_ATTRIBUTE_NOT_SERIALIZED)
           == "private const [NonSerialized] ");
    assert(!PropertyName("count"));
    assert(PropertyName("<Count>k__BackingField") == "Count");
    assert(PropertyName("<Tag>") == "Tag");
    assert(PropertyName("<>") == "<>");
    assert(PropertyName("k__BackingField") == "k__BackingField");
    assert(!PropertyName("<unfinished"));

    const auto both = PARAM_ATTRIBUTE_IN | PARAM_ATTRIBUTE_OUT;
    assert(Parameter(0, false, "T", "p") == "T p");
    assert(Parameter(0, true, "T", "p") == "ref T p");
    assert(Parameter(PARAM_ATTRIBUTE_IN, true, "T", "p") == "in T p");
    assert(Parameter(PARAM_ATTRIBUTE_OUT, true, "T", "p") == "out T p");
    assert(Parameter(both, true, "T", "p") == "ref T p");
    assert(Parameter(PARAM_ATTRIBUTE_IN, false, "T", "p") == "[In] T p");
    assert(Parameter(both, false, "T", "p") == "[Out] T p");
    assert(MethodSignature(METHOD_ATTRIBUTE_PRIVATE, false, "Void", "Reset", "")
           == "private Void Reset()");
    const auto params = Parameter(0, false, "T", "p") + ", " + Parameter(PARAM_ATTRIBUTE_OUT, true, "T", "q");
    assert(MethodSignature(METHOD_ATTRIBUTE_PUBLIC | METHOD_ATTRIBUTE_STATIC, true, "T", "Copy", params)
           == "public static ref T Copy(T p, out T q)");
    assert(MethodSignature(METHOD_ATTRIBUTE_FAMILY | METHOD_ATTRIBUTE_VIRTUAL | METHOD_ATTRIBUTE_NEW_SLOT,
                           false, "T", "Read", "") == "protected virtual T Read()");
}
