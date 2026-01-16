#pragma once

#include "VirtualCamera.h"
#include <string>
#include <memory>
#include <thread>
#include <atomic>

namespace emu {

/// @brief ONVIF Device Service 응답 생성
class OnvifDeviceService {
public:
    OnvifDeviceService(const VirtualCamera& camera, const std::string& host_ip);
    ~OnvifDeviceService();

    // 복사/이동 금지
    OnvifDeviceService(const OnvifDeviceService&) = delete;
    OnvifDeviceService& operator=(const OnvifDeviceService&) = delete;

    /// @brief HTTP 서버 시작
    bool start();

    /// @brief HTTP 서버 정지
    void stop();

    bool is_running() const { return running_; }

    /// @brief SOAP 요청 처리
    std::string handle_soap_request(const std::string& soap_action, const std::string& body);

private:
    void server_thread_func();

    // SOAP 응답 생성기
    std::string make_GetDeviceInformation_response();
    std::string make_GetCapabilities_response();

    const VirtualCamera& camera_;
    std::string host_ip_;
    std::atomic<bool> running_{false};
    std::unique_ptr<std::thread> thread_;

    class Impl;
    std::unique_ptr<Impl> impl_;
};

} // namespace emu
