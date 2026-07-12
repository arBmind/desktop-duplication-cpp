#pragma once
#include "FrameContext.h"

#include "meta/comptr.h"
#include "win32/Geometry.h"
#include "win32/Thread.h"

#include <Windows.h>
#include <d3d11.h>

#include <optional>
#include <thread>

struct CapturedUpdate;

struct Unexpected {
    const char *text{};
};

struct Expected {
    const char *text{};
};

using win32::Point;
using win32::Thread;

struct Capture {
    auto context() const -> const FrameContext & { return m_context; }

    struct SetupArgs {
        int display{}; // index of the display to capture
        ComPtr<ID3D11Device> device; // device used for capturing
        Point offset{}; // offset from desktop to target coordinates
    };
    // stores the configuration
    // only works while no capture is going
    void setup(SetupArgs &&args);

    // NOTE: all the following public methods should be called on the capture thread
    void initialize(); //!< setup the duplication devices
                       //! waits for the next frame or timeouts to allow alertable wait
    auto captureUpdate() -> std::optional<CapturedUpdate>;
    void releaseFrame(); //!< after frame was captured release it before capturing the next
    // note: this is not a destructor to ensure that release is done on the capture thread

private:
    void handleDeviceError(const char *text, HRESULT, std::initializer_list<HRESULT> expected);

private:
    int m_display{};

    FrameContext m_context{};
    ComPtr<ID3D11Device> m_device{};
    ComPtr<IDXGIOutputDuplication> m_dupl;
};

/// Interaction with the Capturing Thread
/// note: all public methods should be called by main thread!
struct CaptureThread {
    CaptureThread() noexcept {}
    ~CaptureThread();

    auto thread() -> Thread & { return m_thread; }

    void start(); ///< start a stopped thread
    void stop(); ///< signal thread to stop and waits

private:
    void run();

private:
    bool m_keepRunning{};
    std::optional<std::jthread> m_stdThread;
    Thread m_thread{};
};
