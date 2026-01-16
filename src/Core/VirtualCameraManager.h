#pragma once

#include "VirtualCamera.h"
#include "PortPlan.h"
#include <vector>
#include <memory>
#include <string>

namespace emu {

/// @brief 가상 카메라 집합 관리
class VirtualCameraManager {
public:
    VirtualCameraManager(const PortPlan& plan);

    /// @brief N개의 가상 카메라 생성
    void create_cameras(int count);

    /// @brief 모든 카메라 정보
    const std::vector<VirtualCamera>& cameras() const { return cameras_; }

    /// @brief 카메라 ID로 검색
    const VirtualCamera* find_by_id(int cam_id) const;

    /// @brief ONVIF 포트로 검색
    const VirtualCamera* find_by_onvif_port(uint16_t port) const;

    /// @brief RTSP 포트로 검색
    const VirtualCamera* find_by_rtsp_port(uint16_t port) const;

private:
    PortPlan plan_;
    std::vector<VirtualCamera> cameras_;
};

} // namespace emu
