#pragma once

#include "VirtualCamera.h"
#include <string>
#include <memory>
#include <thread>
#include <atomic>

namespace emu {

/// @brief RTSP 서버 - live555 기반
/// 각 가상 카메라마다 별도 포트에서 /stream1, /stream2 제공
class RtspServer {
public:
    RtspServer(const VirtualCamera& camera, const std::string& sample_file);
    ~RtspServer();

    // 복사/이동 금지 (RAII)
    RtspServer(const RtspServer&) = delete;
    RtspServer& operator=(const RtspServer&) = delete;

    /// @brief 서버 시작
    bool start();

    /// @brief 서버 정지
    void stop();

    bool is_running() const { return running_; }

private:
    void server_thread_func();

    const VirtualCamera& camera_;
    std::string sample_file_;
    std::atomic<bool> running_{false};
    std::unique_ptr<std::thread> thread_;

    // live555 관련 객체들 (pimpl 패턴으로 구현)
    class Impl;
    std::unique_ptr<Impl> impl_;
};

} // namespace emu
