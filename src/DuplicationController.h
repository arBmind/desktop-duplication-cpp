#pragma once
#include "CaptureThread.h"
#include "FrameUpdater.h"
#include "MainController.h"
#include "Model.h"
#include "PointerUpdater.h"
#include "RenderThread.h"

#include "win32/Thread.h"
#include "win32/ThreadLoop.h"
#include "win32/WaitableTimer.h"
#include "win32/Window.h"

#include <optional>

namespace deskdup {

using win32::Handle;
using win32::Thread;
using win32::ThreadLoop;
using win32::WaitableTimer;
using win32::Window;
using win32::WindowClass;
using win32::WindowWithMessages;

/// main controller that manages the duplication party
/// notes:
/// * all public methods are called from the MainThread
/// * capturing happens in the CaptureThread
/// * rendering happens in the RenderThread
struct DuplicationController {
    struct Args {
        WindowClass const &windowClass;
        MainController &mainController;
        Thread &mainThread;
        WindowWithMessages &outputWindow;
    };
    DuplicationController(Args const &);
    ~DuplicationController();

    void updateDuplicationStatus(DuplicationStatus);
    void updateOutputDimension(Dimension);
    void updateOutputZoom(float zoom);
    void updateCaptureOffset(Vec2f);
    void restart();

private:
    enum class Status {
        Stopped, // from Stopping
        Initial = Stopped,
        Starting, // from Initial/Stopped
        Live, // from Starting or Resuming
        Stopping, // from Live
        Paused, // from Live
        Resuming, // from Paused
        RetryStarting, // from Starting
        Failed, // given up
    };

private:
    auto renderThreadConfig(OperationModeLens) -> RenderThread::Config;

    void startOnMain();
    void pauseOnMain();
    void stopOnMain();
    void resetOnMain();
    void updateStatusOnMain(Status);

    void startCaptureThread(HANDLE targetHandle);
    void runCapture();
    void awaitRetry();
    void retryTimeout();

private:
    void sleepWhilePaused();
    auto setIsLiveOnMain() -> Status;
    auto forwardRenderMessage(const win32::WindowMessage &) -> win32::OptLRESULT;

    friend struct ::WindowRenderer;
    void setError(const std::exception_ptr &); // called on CaptureThread or RenderThread

private:
    std::atomic<Status> m_status{};
    Rect m_displayRect{};

    WindowClass const &m_windowClass;
    MainController &m_controller;
    Thread &m_mainThread;
    WindowWithMessages &m_outputWindow;
    WindowWithMessages m_renderWindow;

    RenderThread m_renderThread;
    Capture m_capture;
    CaptureThread m_captureThread;

    ComPtr<ID3D11Texture2D> m_targetTexture;
    std::optional<FrameUpdater> m_frameUpdater;
    PointerUpdater m_pointerUpdater;

    WaitableTimer m_retryTimer;
};

} // namespace deskdup
