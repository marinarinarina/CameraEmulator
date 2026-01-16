#include <doctest/doctest.h>
#include "../src/Core/PortPlan.h"
#include "../src/Core/VirtualCamera.h"
#include "../src/Core/VirtualCameraManager.h"

using namespace emu;

TEST_SUITE("Port Allocation") {
    TEST_CASE("PortPlan assigns stable unique ports") {
        PortPlan plan(8000, 8500);
        
        auto cam1 = plan.for_cam(1);
        auto cam2 = plan.for_cam(2);
        auto cam3 = plan.for_cam(3);

        CHECK(cam1.onvif_port == 8001);
        CHECK(cam1.rtsp_port == 8501);
        
        CHECK(cam2.onvif_port == 8002);
        CHECK(cam2.rtsp_port == 8502);
        
        CHECK(cam3.onvif_port == 8003);
        CHECK(cam3.rtsp_port == 8503);

        // 포트 충돌 없음
        CHECK(cam1.onvif_port != cam2.onvif_port);
        CHECK(cam1.rtsp_port != cam2.rtsp_port);
    }

    TEST_CASE("PortPlan handles large camera counts") {
        PortPlan plan(8000, 8500);
        
        auto cam64 = plan.for_cam(64);
        auto cam128 = plan.for_cam(128);

        CHECK(cam64.onvif_port == 8064);
        CHECK(cam64.rtsp_port == 8564);
        
        CHECK(cam128.onvif_port == 8128);
        CHECK(cam128.rtsp_port == 8628);
    }
}

TEST_SUITE("Virtual Camera") {
    TEST_CASE("VirtualCamera initialization") {
        VirtualCamera cam(1, 8001, 8501);

        CHECK(cam.cam_id == 1);
        CHECK(cam.onvif_port == 8001);
        CHECK(cam.rtsp_port == 8501);
        
        CHECK_FALSE(cam.uuid.empty());
        CHECK(cam.uuid.find("urn:uuid:") != std::string::npos);
        
        CHECK(cam.manufacturer == "EmuCam");
        CHECK(cam.model == "EmuModel-X");
        CHECK(cam.firmware_version == "1.0.0");
    }

    TEST_CASE("VirtualCamera has two profiles") {
        VirtualCamera cam(5, 8005, 8505);

        // Main 프로파일
        CHECK(cam.main_profile.name == "MainProfile");
        CHECK(cam.main_profile.width == 1920);
        CHECK(cam.main_profile.height == 1080);
        CHECK(cam.main_profile.fps == 30);
        CHECK(cam.main_profile.encoding == "H264");
        CHECK(cam.main_profile.stream_path == "/stream1");

        // Sub 프로파일
        CHECK(cam.sub_profile.name == "SubProfile");
        CHECK(cam.sub_profile.width == 640);
        CHECK(cam.sub_profile.height == 430);
        CHECK(cam.sub_profile.fps == 30);
        CHECK(cam.sub_profile.encoding == "H264");
        CHECK(cam.sub_profile.stream_path == "/stream2");
    }

    TEST_CASE("VirtualCamera generates correct URLs") {
        VirtualCamera cam(10, 8010, 8510);
        std::string host = "192.168.1.100";

        std::string device_url = cam.get_device_service_url(host);
        CHECK(device_url == "http://192.168.1.100:8010/onvif/device_service");

        std::string media_url = cam.get_media_service_url(host);
        CHECK(media_url == "http://192.168.1.100:8010/onvif/media_service");

        std::string rtsp1 = cam.get_rtsp_uri(host, "/stream1");
        CHECK(rtsp1 == "rtsp://192.168.1.100:8510/stream1");

        std::string rtsp2 = cam.get_rtsp_uri(host, "/stream2");
        CHECK(rtsp2 == "rtsp://192.168.1.100:8510/stream2");
    }
}

TEST_SUITE("Virtual Camera Manager") {
    TEST_CASE("VirtualCameraManager creates N cameras") {
        PortPlan plan(8000, 8500);
        VirtualCameraManager mgr(plan);

        mgr.create_cameras(16);
        CHECK(mgr.cameras().size() == 16);

        mgr.create_cameras(32);
        CHECK(mgr.cameras().size() == 32);
    }

    TEST_CASE("VirtualCameraManager finds camera by ID") {
        PortPlan plan(8000, 8500);
        VirtualCameraManager mgr(plan);
        mgr.create_cameras(10);

        const VirtualCamera* cam5 = mgr.find_by_id(5);
        REQUIRE(cam5 != nullptr);
        CHECK(cam5->cam_id == 5);
        CHECK(cam5->onvif_port == 8005);
        CHECK(cam5->rtsp_port == 8505);

        const VirtualCamera* cam999 = mgr.find_by_id(999);
        CHECK(cam999 == nullptr);
    }

    TEST_CASE("VirtualCameraManager finds camera by ports") {
        PortPlan plan(8000, 8500);
        VirtualCameraManager mgr(plan);
        mgr.create_cameras(20);

        const VirtualCamera* cam_onvif = mgr.find_by_onvif_port(8015);
        REQUIRE(cam_onvif != nullptr);
        CHECK(cam_onvif->cam_id == 15);

        const VirtualCamera* cam_rtsp = mgr.find_by_rtsp_port(8515);
        REQUIRE(cam_rtsp != nullptr);
        CHECK(cam_rtsp->cam_id == 15);

        const VirtualCamera* not_found = mgr.find_by_onvif_port(9999);
        CHECK(not_found == nullptr);
    }
}
