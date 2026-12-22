cmake_minimum_required(VERSION 3.20)
project(StandaloneTests LANGUAGES CXX)

enable_testing()
set(CMAKE_CXX_EXTENSIONS OFF)
set(JNI_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../../main/jni")

function(add_cpp_test name)
    add_executable(${name} "${name}.cpp" ${ARGN})
    target_include_directories(${name} PRIVATE "${JNI_DIR}")
    target_compile_features(${name} PRIVATE cxx_std_20)
    if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
        # 两套测试都使用 assert，Release 构建也不能跳过断言。
        target_compile_options(${name} PRIVATE -Wall -Wextra -Werror -UNDEBUG)
    endif()
    if(NOT CMAKE_CROSSCOMPILING)
        add_test(NAME ${name} COMMAND ${name})
    endif()
endfunction()

add_cpp_test(DllListTest "${JNI_DIR}/config/DllList.cpp")
add_cpp_test(CSharpTest
    "${JNI_DIR}/format/TypeFormatter.cpp"
    "${JNI_DIR}/format/FieldFormatter.cpp"
    "${JNI_DIR}/format/MethodFormatter.cpp"
)
