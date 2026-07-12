#include "RenderThread.h"

#include "meta/void_coroutine.h"

namespace deskdup {

RenderThread::RenderThread(Config const &config)
    : m_windowRenderer{config} {}

RenderThread::~RenderThread() {
    if (m_stdThread) stop();
}

void RenderThread::start() {
    if (m_stdThread) return; // already started
    m_threadLoop.enableAwaitAlerts();
    m_stdThread.emplace([this] { m_threadLoop.run(); });
    m_thread = win32::Thread::fromStd(*m_stdThread);
}

void RenderThread::stop() {
    [](RenderThread &self) -> void {
        co_await resumeOn(self.m_thread);
        self.m_threadLoop.quit();
    }(*this);
    m_stdThread.reset();
    m_thread = win32::Thread{};
}

void RenderThread::reset() {
    co_await resumeOn(m_thread);
    if (m_hasFrameHandle) {
        uninstallNextFrame();
    }
    m_windowRenderer.reset();
    m_hasFrameRendered = false;
    m_isDirty = false;
}

void RenderThread::renderFrame() {
    if (m_hasFrameRendered) {
        m_isDirty = true;
        return;
    }
    m_windowRenderer.render();
    m_hasFrameRendered = true;
    m_isDirty = false;
    if (!m_hasFrameHandle) {
        installNextFrame();
    }
}

void RenderThread::initializeRenderer(WindowRenderer::InitArgs initArgs) {
    co_await resumeOn(m_thread);
    m_windowRenderer.init(std::move(initArgs));
}

void RenderThread::resizeWindow(Dimension dimension) {
    co_await resumeOn(m_thread);
    m_windowRenderer.resize(dimension);
    updated();
}

void RenderThread::zoomOutput(float zoom) {
    co_await resumeOn(m_thread);
    m_windowRenderer.zoomOutput(zoom);
    updated();
}

void RenderThread::updateOffset(Vec2f offset) {
    co_await resumeOn(m_thread);
    m_windowRenderer.updateOffset(offset);
}

void RenderThread::updated() {
    if (!m_windowRenderer.isInitialized()) return;
    m_isDirty = true;
    if (!m_hasFrameHandle) {
        installNextFrame();
    }
}

void RenderThread::installNextFrame() {
    m_waitFrameHandle = m_windowRenderer.frameLatencyWaitable();
    m_threadLoop.addAwaitableMember<&RenderThread::nextFrame>(m_waitFrameHandle.get(), this);
    m_hasFrameHandle = true;
}

void RenderThread::uninstallNextFrame() {
    m_threadLoop.removeAwaitable(m_waitFrameHandle.get());
    m_waitFrameHandle.reset();
    m_hasFrameHandle = false;
}

auto RenderThread::nextFrame(HANDLE) -> win32::ThreadLoop::Keep {
    if (m_isDirty) {
        m_windowRenderer.render();
        m_isDirty = false;
        m_hasFrameRendered = true;
    }
    else if (m_hasFrameRendered) {
        m_hasFrameRendered = false;
    }
    else {
        uninstallNextFrame();
    }
    return win32::ThreadLoop::Keep::Yes;
}

} // namespace deskdup
