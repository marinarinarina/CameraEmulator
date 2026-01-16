#pragma once

#include <cstdint>
#include <string>

namespace emu {

/// @brief 포트 할당 계획 - 각 가상 카메라마다 고유 ONVIF/RTSP 포트 할당
class PortPlan {
public:
    struct CameraPorts {
        uint16_t onvif_port;
        uint16_t rtsp_port;
    };

    PortPlan(uint16_t onvif_base, uint16_t rtsp_base)
        : onvif_base_(onvif_base), rtsp_base_(rtsp_base) {}

    /// @brief 카메라 ID에 해당하는 포트 쌍 반환
    CameraPorts for_cam(int cam_id) const {
        return {
            static_cast<uint16_t>(onvif_base_ + cam_id),
            static_cast<uint16_t>(rtsp_base_ + cam_id)
        };
    }

    uint16_t onvif_base() const { return onvif_base_; }
    uint16_t rtsp_base() const { return rtsp_base_; }

private:
    uint16_t onvif_base_;
    uint16_t rtsp_base_;
};

} // namespace emu
