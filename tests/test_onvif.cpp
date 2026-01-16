#include <doctest/doctest.h>
#include "../src/Core/VirtualCamera.h"
#include "../src/Core/OnvifMediaService.h"
#include <string>

using namespace emu;

TEST_SUITE("ONVIF Media Service") {
    TEST_CASE("GetProfiles response contains two profiles") {
        VirtualCamera cam(1, 8001, 8501);
        OnvifMediaService media(cam, "192.168.1.100");

        std::string response = media.handle_soap_request("GetProfiles", "");

        // XML 응답 검증
        CHECK(response.find("<?xml") != std::string::npos);
        CHECK(response.find("GetProfilesResponse") != std::string::npos);
        
        // Main 프로파일
        CHECK(response.find("MainProfile") != std::string::npos);
        CHECK(response.find("1920") != std::string::npos);
        CHECK(response.find("1080") != std::string::npos);
        CHECK(response.find("H264") != std::string::npos);
        
        // Sub 프로파일
        CHECK(response.find("SubProfile") != std::string::npos);
        CHECK(response.find("640") != std::string::npos);
        CHECK(response.find("430") != std::string::npos);
    }

    TEST_CASE("GetStreamUri returns correct RTSP URI") {
        VirtualCamera cam(5, 8005, 8505);
        OnvifMediaService media(cam, "10.0.0.5");

        // Main 프로파일
        std::string response_main = media.handle_soap_request("GetStreamUri", "profile_main_5");
        CHECK(response_main.find("GetStreamUriResponse") != std::string::npos);
        CHECK(response_main.find("rtsp://10.0.0.5:8505/stream1") != std::string::npos);

        // Sub 프로파일
        std::string response_sub = media.handle_soap_request("GetStreamUri", "profile_sub_5");
        CHECK(response_sub.find("rtsp://10.0.0.5:8505/stream2") != std::string::npos);
    }

    TEST_CASE("Unsupported method returns fault") {
        VirtualCamera cam(1, 8001, 8501);
        OnvifMediaService media(cam, "192.168.1.1");

        std::string response = media.handle_soap_request("UnsupportedMethod", "");
        
        CHECK(response.find("s:Fault") != std::string::npos);
        CHECK(response.find("Method not supported") != std::string::npos);
    }
}

TEST_SUITE("ONVIF Response XML Format") {
    TEST_CASE("GetStreamUri response has valid structure") {
        VirtualCamera cam(10, 8010, 8510);
        OnvifMediaService media(cam, "127.0.0.1");

        std::string response = media.handle_soap_request("GetStreamUri", "profile_main_10");

        // SOAP Envelope 구조
        CHECK(response.find("s:Envelope") != std::string::npos);
        CHECK(response.find("s:Body") != std::string::npos);
        
        // ONVIF 네임스페이스
        CHECK(response.find("xmlns:trt") != std::string::npos);
        CHECK(response.find("xmlns:tt") != std::string::npos);
        
        // MediaUri 요소
        CHECK(response.find("<trt:MediaUri>") != std::string::npos);
        CHECK(response.find("<tt:Uri>") != std::string::npos);
    }
}
