// The C++ allocation functions for apps whose creator's code uses std::vector or std::string.
// The firmware exports malloc and free to apps, but no C++ runtime, so we define them on top of
// those. Include it in one file of the app only.

#pragma once

#include <cstddef>
#include <cstdlib>
#include <new>

void* operator new(const std::size_t size) { return std::malloc(size ? size : 1); }
void* operator new[](const std::size_t size) { return std::malloc(size ? size : 1); }
void operator delete(void* pointer) noexcept { std::free(pointer); }
void operator delete[](void* pointer) noexcept { std::free(pointer); }
void operator delete(void* pointer, std::size_t) noexcept { std::free(pointer); }
void operator delete[](void* pointer, std::size_t) noexcept { std::free(pointer); }

// Apps are built without exceptions, and the firmware exports no abort, so these trap where the
// standard library would throw, which restarts the Sticky. An app cannot recover from running
// out of memory, so we prefer that to running on with a null pointer.
namespace std {
void __throw_bad_alloc() { __builtin_trap(); }
void __throw_length_error(const char*) { __builtin_trap(); }
void __throw_bad_array_new_length() { __builtin_trap(); }
void __throw_out_of_range_fmt(const char*, ...) { __builtin_trap(); }
}  // namespace std

// The assertions that compile std::string into an app call abort when one fails.
extern "C" void abort() { __builtin_trap(); }
