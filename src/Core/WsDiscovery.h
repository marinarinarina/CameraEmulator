#pragma once

#include "VirtualCameraManager.h"
#include <string>
#include <memory>
#include <thread>
#include <atomic>

namespace emu {

/// @brief WS-Discovery 서버 (UDP 3702)
/// ONVIF Probe 요청을 받아 ProbeMatch 응답
class WsDiscovery {
public:
    WsDiscovery(VirtualCameraManager& camera_mgr, const std::string& host_ip);
    ~WsDiscovery();

    // 복사/이동 금지
    WsDiscovery(const WsDiscovery&) = delete;
    WsDiscovery& operator=(const WsDiscovery&) = delete;

    /// @brief 서버 시작 (UDP 3702 바인드)
    bool start();

    /// @brief 서버 정지
    void stop();

    bool is_running() const { return running_; }

private:
    void server_thread_func();

    // ProbeMatch 응답 생성
    std::string make_probe_match_response(const VirtualCamera& camera);

    VirtualCameraManager& camera_mgr_;
    std::string host_ip_;
    std::atomic<bool> running_{false};
    std::unique_ptr<std::thread> thread_;

    class Impl;
    std::unique_ptr<Impl> impl_;
};

} // namespace emu
