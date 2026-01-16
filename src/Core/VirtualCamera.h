#pragma once

#include <string>
#include <cstdint>

namespace emu {

/// @brief 가상 카메라 정보
struct VirtualCamera {
    int cam_id;
    std::string uuid;
    uint16_t onvif_port;
    uint16_t rtsp_port;

    // ONVIF 디바이스 정보
    std::string manufacturer = "EmuCam";
    std::string model = "EmuModel-X";
    std::string firmware_version = "1.0.0";
    std::string serial_number;
    std::string hardware_id;

    // Main/Sub 프로파일 정보
    struct Profile {
        std::string name;
        std::string token;
        std::string encoding;  // H.264, H.265
        int width;
        int height;
        int fps;
        int bitrate;
        std::string stream_path;  // "/stream1" 또는 "/stream2"
    };

    Profile main_profile;
    Profile sub_profile;

    VirtualCamera(int id, uint16_t onvif, uint16_t rtsp);

    std::string get_device_service_url(const std::string& host_ip) const;
    std::string get_media_service_url(const std::string& host_ip) const;
    std::string get_rtsp_uri(const std::string& host_ip, const std::string& stream_path) const;
};

} // namespace emu
