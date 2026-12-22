#include "Dumper.h"
#include "universe.h"
#include "config/DllList.h"
#include "format/CSharp.h"
#include "io/OutputDirectory.h"
#include "output/TypeWriter.h"

#include <android/log.h>
#include <cerrno>
#include <cstring>
#include <dlfcn.h>
#include <elf.h>
#include <fstream>
#include <stdint.h>
#include <string>
#include <unordered_map>
#include <vector>

using namespace BNM;
using namespace BNM::IL2CPP;

uintptr_t RVA_to_FileOffset(uintptr_t rva);

uintptr_t GetIL2CPPBase() {
    static uintptr_t base = 0;
    if (base == 0) {
        Dl_info info;
        auto adr = (BNM_PTR) BNM::Internal::GetIl2CppMethod(BNM_OBFUSCATE_TMP(BNM_IL2CPP_API_il2cpp_domain_get_assemblies));
        if (dladdr((void *) adr, &info)) {
            base = reinterpret_cast<uintptr_t>(info.dli_fbase);
        }
    }
    return base;
}

static const char* (*il2cpp_get_param_name_fn)(const MethodInfo*, uint32_t) = nullptr;

static void (*il2cpp_field_static_get_value_fn)(void*, void*) = nullptr;

static bool (*il2cpp_class_is_valuetype_fn)(const Il2CppClass *) = nullptr;

static uint16_t (*il2cpp_param_get_attrs_fn)(const Il2CppType*) = nullptr;

void InitIL2CPPExports() {
    if (il2cpp_get_param_name_fn) return;

    void* handle = dlopen("libil2cpp.so", RTLD_NOW);
    if (!handle) return;

    il2cpp_get_param_name_fn = (const char* (*)(const MethodInfo*, uint32_t))
        dlsym(handle, "il2cpp_method_get_param_name");
    if (!il2cpp_field_static_get_value_fn)
        il2cpp_field_static_get_value_fn = (void (*)(void*, void*))
            dlsym(handle, "il2cpp_field_static_get_value");
    if (!il2cpp_class_is_valuetype_fn)
        il2cpp_class_is_valuetype_fn = (bool (*)(const Il2CppClass *))
            dlsym(handle, "il2cpp_class_is_valuetype");
    if (!il2cpp_param_get_attrs_fn)
        il2cpp_param_get_attrs_fn = (uint16_t (*)(const Il2CppType*))
            dlsym(handle, "il2cpp_param_get_attrs");
}

std::string GetParameterName(const MethodInfo* method, int index) {
    if (!il2cpp_get_param_name_fn) {
        return "arg" + std::to_string(index); // fallback
    }

    const char* name = il2cpp_get_param_name_fn(method, index);
    return name ? name : ("arg" + std::to_string(index));
}

std::string GetMethodSignature(BNM::MethodBase method) {
    if (!method.IsValid()) return "unknown()";

    const auto* info = method.GetInfo();
    const auto returnType = output::TypeName(BNM::Class(info->return_type));
    std::string params;
    for (int i = 0; i < info->parameters_count; ++i) {
        const auto* paramType = info->parameters[i];
        const auto name = GetParameterName(info, i);
        const auto attrs = il2cpp_param_get_attrs_fn ? il2cpp_param_get_attrs_fn(paramType)
                                                     : paramType->attrs;
        if (i) params += ", ";
        params += csharp::Parameter(attrs, paramType->byref, output::TypeName(BNM::Class(paramType)), name);
    }
    return csharp::MethodSignature(info->flags, info->return_type->byref, returnType, info->name, params);
}

uintptr_t GetStaticMethodRVA(const MethodInfo* method) {
    if (!method || !method->methodPointer) return 0;

    uintptr_t runtimeAddr = (uintptr_t)method->methodPointer;
    uintptr_t runtimeBase = GetIL2CPPBase();
    if (runtimeBase == 0) return 0;

    return runtimeAddr - runtimeBase;
}

uintptr_t GetMethodVA(const MethodInfo* method) {
    if (!method) return 0;
    return (uintptr_t)method->methodPointer;
}


// 获取类的Il2CppClass地址（地址）
uintptr_t GetClassStaticAddress(BNM::Class cls) {
    if (!cls) return 0;

    // 直接获取Il2CppClass指针
    auto clazz = cls.GetClass();
    if (!clazz) return 0;

    // 返回类的静态地址
    return reinterpret_cast<uintptr_t>(clazz);
}

static void WriteEnumMembers(BNM::Class cls, std::ostream& outFile, const std::string& indent) {
    auto clazz = cls.GetClass();
    std::vector<BNM::FieldBase> enumFields;
    for (const auto& field : cls.GetFields()) {
        auto* info = field.GetInfo();
        if (!info || info->parent != clazz || std::string(info->name) == "value__") continue;
        enumFields.push_back(field);
    }

    for (size_t i = 0; i < enumFields.size(); ++i) {
        auto* info = enumFields[i].GetInfo();
        int64_t enumValue = 0;
        if (il2cpp_field_static_get_value_fn) {
            il2cpp_field_static_get_value_fn((void*)info, &enumValue);
        } else {
            enumValue = i;
        }
        outFile << indent << info->name << " = " << std::dec << enumValue;
        if (i + 1 < enumFields.size()) outFile << ",";
        outFile << std::endl;
    }
}

void DumpClassToFile(BNM::Class cls, std::ofstream& outFile, uintptr_t libBase, int indent, bool isNested) {
    if (!cls) return;
    auto clazz = cls.GetClass();
    const std::string namespaceName = clazz->namespaze ? clazz->namespaze : "";
    const bool writeNamespace = !isNested && !namespaceName.empty();
    if (writeNamespace) {
        outFile << "namespace " << namespaceName << " {" << std::endl << std::endl;
        ++indent;
    }

    const std::string indentStr(indent, '\t');
    const std::string classIndentStr = indentStr + "\t";
    outFile << indentStr << "// " << clazz->image->name << std::endl;
    outFile << indentStr << "// Class VA: 0x" << std::hex << std::uppercase << GetClassStaticAddress(cls) << std::endl;

    const bool valueType = !clazz->enumtype && il2cpp_class_is_valuetype_fn && il2cpp_class_is_valuetype_fn(clazz);
    output::WriteTypeHeader(outFile, cls, indentStr, isNested, valueType);
    if (clazz->enumtype) {
        WriteEnumMembers(cls, outFile, classIndentStr);
    } else {
        output::WriteFields(outFile, cls, classIndentStr);
        outFile << std::endl << classIndentStr << "// Methods" << std::endl;
        for (auto& method : cls.GetMethods()) {
            if (!method.IsValid() || method.GetInfo()->klass != clazz) continue;
            std::string signature = GetMethodSignature(method);
            uintptr_t rva = GetStaticMethodRVA(method.GetInfo());
            uintptr_t va = GetMethodVA(method.GetInfo());
            uintptr_t fileOffset = RVA_to_FileOffset(rva);

            outFile << classIndentStr << signature << ";" << std::endl;
            outFile << classIndentStr << "// VA: 0x" << std::hex << std::uppercase << va
                    << " RVA: 0x" << rva
                    << " Offset: 0x" << fileOffset << std::uppercase << std::endl;
        }

        // 输出嵌套类型（包括嵌套枚举）
        if (clazz->nestedTypes && clazz->nested_type_count > 0) {
            outFile << std::endl << classIndentStr << "// Nested types" << std::endl;
            for (int i = 0; i < clazz->nested_type_count; ++i) {
                BNM::Class nestedClass(clazz->nestedTypes[i]);
                DumpClassToFile(nestedClass, outFile, libBase, indent + 1, true);
            }
        }
    }
    outFile << indentStr << "}" << std::endl;
    if (writeNamespace) {
        outFile << std::string(indent - 1, '\t') << "} // namespace " << namespaceName << std::endl;
    }
    outFile << std::endl;
}

void DumpAssemblyInfoToFile(const std::string& dumpDir) {
    const auto dlls = config::LoadDllList(dumpDir + "/dumpDllList.txt");

    for (const auto& dllName : dlls) {
        std::string path = dumpDir + "/" + dllName + "_Dump.cs";
        std::ofstream outFile(path);
        if (!outFile.is_open()) {
            __android_log_print(ANDROID_LOG_ERROR, "DUMP", "无法打开文件: %s (%d)", path.c_str(), errno);
            continue;
        }

        Image ass = Image(dllName);
        if (ass.GetClasses().empty()) {
            __android_log_print(ANDROID_LOG_WARN, "DUMP", "跳过未找到的程序集: %s", dllName.c_str());
            outFile.close();
            continue;
        }

        uintptr_t libBase = GetIL2CPPBase();
        auto classes = ass.GetClasses();

        std::unordered_map<std::string, std::vector<BNM::Class>> namespaceMap;
        for (auto &cls : classes) {
            auto clazz = cls.GetClass();
            if (clazz->declaringType) continue; // 跳过嵌套类
            std::string ns = clazz->namespaze ? clazz->namespaze : "";
            namespaceMap[ns].push_back(cls);
        }

        for (auto &[ns, classesInNs] : namespaceMap) {
            for (auto &cls : classesInNs) {
                DumpClassToFile(cls, outFile, libBase, 0, false);
            }
        }

        outFile.close();
        __android_log_print(ANDROID_LOG_INFO, "DUMP", "导出完成: %s", path.c_str());
    }
}

uintptr_t RVA_to_FileOffset(uintptr_t rva) {
    Dl_info info;
    if (dladdr((void*)GetIL2CPPBase(), &info) == 0) {
        __android_log_print(ANDROID_LOG_ERROR, "DUMP", "dladdr failed");
        return 0;
    }

    // 检查ELF魔数以确定是32位还是64位
    unsigned char *base = (unsigned char *)info.dli_fbase;
    if (memcmp(base, ELFMAG, SELFMAG) != 0) {
        __android_log_print(ANDROID_LOG_ERROR, "DUMP", "Not a valid ELF file");
        return 0;
    }

    int elf_class = base[EI_CLASS];

    if (elf_class == ELFCLASS64) {
        Elf64_Ehdr *ehdr = (Elf64_Ehdr *)base;
        Elf64_Phdr *phdr = (Elf64_Phdr *)(base + ehdr->e_phoff);

        for (int i = 0; i < ehdr->e_phnum; i++) {
            if (phdr[i].p_type == PT_LOAD) {
                uintptr_t seg_start = phdr[i].p_vaddr;
                uintptr_t seg_end = seg_start + phdr[i].p_memsz;

                if (rva >= seg_start && rva < seg_end) {
                    return (rva - seg_start) + phdr[i].p_offset;
                }
            }
        }
    } else if (elf_class == ELFCLASS32) {
        Elf32_Ehdr *ehdr = (Elf32_Ehdr *)base;
        Elf32_Phdr *phdr = (Elf32_Phdr *)(base + ehdr->e_phoff);

        for (int i = 0; i < ehdr->e_phnum; i++) {
            if (phdr[i].p_type == PT_LOAD) {
                uintptr_t seg_start = phdr[i].p_vaddr;
                uintptr_t seg_end = seg_start + phdr[i].p_memsz;

                if (rva >= seg_start && rva < seg_end) {
                    return (rva - seg_start) + phdr[i].p_offset;
                }
            }
        }
    }

    __android_log_print(ANDROID_LOG_WARN, "DUMP", "RVA 0x%lx not found in any segment", rva);
    return 0;
}

void DumpBaseAddressToFile(const std::string& dumpDir) {
    uintptr_t base = GetIL2CPPBase();

    // 单独存放基址的文件
    std::string baseAddressPath = dumpDir + "/base_address.txt";
    std::ofstream outFile(baseAddressPath);
    if (outFile.is_open()) {
        outFile << "0x" << std::hex << std::uppercase << base;
        outFile.close();
    }
}

void start() {
    InitIL2CPPExports();
    const auto dumpDir = storage::PrepareOutputDirectory();
    DumpBaseAddressToFile(dumpDir);
    DumpAssemblyInfoToFile(dumpDir);
}
