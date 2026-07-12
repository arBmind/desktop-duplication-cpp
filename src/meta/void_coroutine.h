#pragma once
#include <coroutine>

// #define INSPECT_COROUTINE_ALLOCATIONS
#ifdef INSPECT_COROUTINE_ALLOCATIONS
#    include <new>
#    include <print>
#    include <stacktrace>
#endif

template<typename... Args>
struct std::coroutine_traits<void, Args...> {
    struct promise_type {
        void get_return_object() noexcept {}
        auto initial_suspend() noexcept -> std::suspend_never { return {}; }
        auto final_suspend() noexcept -> std::suspend_never { return {}; }
        void return_void() noexcept {}
        void unhandled_exception() {}

#ifdef INSPECT_COROUTINE_ALLOCATIONS
        static void *operator new(size_t frameSize) {
            auto ptr = ::operator new(frameSize);
            std::println("███ new coroutine {:x} [{}]", std::bit_cast<uintptr_t>(ptr), frameSize);
            std::println("{}", std::stacktrace::current());
            return ptr;
        }
        static void operator delete(void *ptr, std::size_t frameSize) noexcept {
            ::operator delete(ptr, frameSize);
            std::println("███ free coroutine {:x}, [{}]", std::bit_cast<uintptr_t>(ptr), frameSize);
        }
#endif
    };
};
