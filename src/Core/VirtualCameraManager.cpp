#include "VirtualCameraManager.h"
#include "Logger.h"
#include <algorithm>

namespace emu {

VirtualCameraManager::VirtualCameraManager(const PortPlan& plan)
    : plan_(plan)
{
}

void VirtualCameraManager::create_cameras(int count) {
    cameras_.clear();
    cameras_.reserve(count);

    for (int i = 1; i <= count; ++i) {
        auto ports = plan_.for_cam(i);
        cameras_.emplace_back(i, ports.onvif_port, ports.rtsp_port);
    }

    Logger::instance().info("Created " + std::to_string(count) + " virtual cameras");
}

const VirtualCamera* VirtualCameraManager::find_by_id(int cam_id) const {
    auto it = std::find_if(cameras_.begin(), cameras_.end(),
        [cam_id](const VirtualCamera& cam) { return cam.cam_id == cam_id; });
    return (it != cameras_.end()) ? &(*it) : nullptr;
}

const VirtualCamera* VirtualCameraManager::find_by_onvif_port(uint16_t port) const {
    auto it = std::find_if(cameras_.begin(), cameras_.end(),
        [port](const VirtualCamera& cam) { return cam.onvif_port == port; });
    return (it != cameras_.end()) ? &(*it) : nullptr;
}

const VirtualCamera* VirtualCameraManager::find_by_rtsp_port(uint16_t port) const {
    auto it = std::find_if(cameras_.begin(), cameras_.end(),
        [port](const VirtualCamera& cam) { return cam.rtsp_port == port; });
    return (it != cameras_.end()) ? &(*it) : nullptr;
}

} // namespace emu
