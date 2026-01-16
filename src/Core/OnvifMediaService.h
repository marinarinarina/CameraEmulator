#pragma once

#include "VirtualCamera.h"
#include <string>
#include <memory>

namespace emu {

/// @brief ONVIF Media Service 응답 생성
class OnvifMediaService {
public:
    OnvifMediaService(const VirtualCamera& camera, const std::string& host_ip);

    /// @brief SOAP 요청 처리
    std::string handle_soap_request(const std::string& soap_action, const std::string& body);

private:
    // SOAP 응답 생성기
    std::string make_GetProfiles_response();
    std::string make_GetStreamUri_response(const std::string& profile_token);

    const VirtualCamera& camera_;
    std::string host_ip_;
};

} // namespace emu
