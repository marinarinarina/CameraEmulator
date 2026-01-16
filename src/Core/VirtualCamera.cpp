#include "VirtualCamera.h"
#include <sstream>
#include <iomanip>

namespace emu {

VirtualCamera::VirtualCamera(int id, uint16_t onvif, uint16_t rtsp)
    : cam_id(id), onvif_port(onvif), rtsp_port(rtsp)
{
    // UUID 생성 (간단히 고정 패턴 + cam_id)
    std::ostringstream oss;
    oss << "urn:uuid:00000000-0000-0000-0000-"
        << std::setfill('0') << std::setw(12) << std::hex << cam_id;
    uuid = oss.str();

    // 시리얼 번호 & 하드웨어 ID
    serial_number = "EMU" + std::to_string(cam_id);
    hardware_id = "HWID" + std::to_string(cam_id);

    // Main 프로파일 (1920x1080, 30fps, H.264, 3712kbps)
    main_profile.name = "MainProfile";
    main_profile.token = "profile_main_" + std::to_string(cam_id);
    main_profile.encoding = "H264";
    main_profile.width = 1920;
    main_profile.height = 1080;
    main_profile.fps = 30;
    main_profile.bitrate = 3712;
    main_profile.stream_path = "/stream1";

    // Sub 프로파일 (640x430, 30fps, H.264, 512kbps)
    sub_profile.name = "SubProfile";
    sub_profile.token = "profile_sub_" + std::to_string(cam_id);
    sub_profile.encoding = "H264";
    sub_profile.width = 640;
    sub_profile.height = 430;
    sub_profile.fps = 30;
    sub_profile.bitrate = 512;
    sub_profile.stream_path = "/stream2";
}

std::string VirtualCamera::get_device_service_url(const std::string& host_ip) const {
    return "http://" + host_ip + ":" + std::to_string(onvif_port) + "/onvif/device_service";
}

std::string VirtualCamera::get_media_service_url(const std::string& host_ip) const {
    return "http://" + host_ip + ":" + std::to_string(onvif_port) + "/onvif/media_service";
}

std::string VirtualCamera::get_rtsp_uri(const std::string& host_ip, const std::string& stream_path) const {
    return "rtsp://" + host_ip + ":" + std::to_string(rtsp_port) + stream_path;
}

} // namespace emu
