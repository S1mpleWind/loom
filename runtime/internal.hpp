#pragma once
#include <cstddef>
#include <cstdint>
#include <vector>

// Private C++ interface shared by runtime translation units. Generated LLVM
// continues to use the extern "C" lab_* ABI.
namespace lab::runtime {
using I = std::int64_t;
struct Object {
    std::vector<I> values;
    std::vector<unsigned char> composite;
};
Object &object(I handle);
I make_object(std::size_t length);
[[noreturn]] void error(const char *message);
} // namespace lab::runtime
