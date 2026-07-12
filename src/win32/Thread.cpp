#include "Thread.h"

#include <Windows.h>

namespace win32 {
namespace {

auto GetCurrentThreadHandle() -> HANDLE {
    auto output = HANDLE{};
    const auto process = GetCurrentProcess();
    const auto thread = GetCurrentThread();
    const auto desiredAccess = 0;
    const auto inheritHandle = false;
    const auto options = DUPLICATE_SAME_ACCESS;
    const auto success = DuplicateHandle(process, thread, process, &output, desiredAccess, inheritHandle, options);
    (void)success;
    return output;
}

} // namespace

auto Thread::fromCurrent() -> Thread { return Thread{GetCurrentThreadHandle()}; }

auto Thread::fromStd(std::jthread &stdThread) -> Thread {
    auto output = HANDLE{};
    const auto process = GetCurrentProcess();
    const auto thread = stdThread.native_handle();
    const auto desiredAccess = 0;
    const auto inheritHandle = false;
    const auto options = DUPLICATE_SAME_ACCESS;
    const auto success = DuplicateHandle(process, thread, process, &output, desiredAccess, inheritHandle, options);
    (void)success;
    return Thread{output};
}

} // namespace win32
