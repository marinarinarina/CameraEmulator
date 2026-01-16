#include "OnvifDeviceService.h"
#include "Logger.h"
#include <sstream>

namespace emu {

// HTTP 서버 pimpl
class OnvifDeviceService::Impl {
public:
    Impl() {}
    ~Impl() {}

    bool setup(uint16_t port) {
        // TODO: HTTP 서버 초기화 (간단한 소켓 서버 또는 boost::asio)
        Logger::instance().info("ONVIF Device Service HTTP server setup on port " + std::to_string(port));
        return true;
    }

    void run() {
        // TODO: HTTP 요청 대기 및 처리
        Logger::instance().debug("ONVIF Device Service event loop running");
    }

    void shutdown() {
        Logger::instance().info("ONVIF Device Service shutdown");
    }
};

OnvifDeviceService::OnvifDeviceService(const VirtualCamera& camera, const std::string& host_ip)
    : camera_(camera), host_ip_(host_ip), impl_(std::make_unique<Impl>())
{
}

OnvifDeviceService::~OnvifDeviceService() {
    stop();
}

bool OnvifDeviceService::start() {
    if (running_) {
        Logger::instance().warning("ONVIF Device Service already running for cam " + std::to_string(camera_.cam_id));
        return false;
    }

    if (!impl_->setup(camera_.onvif_port)) {
        Logger::instance().error("Failed to setup ONVIF Device Service for cam " + std::to_string(camera_.cam_id));
        return false;
    }

    running_ = true;
    thread_ = std::make_unique<std::thread>(&OnvifDeviceService::server_thread_func, this);

    Logger::instance().info("ONVIF Device Service started for cam " + std::to_string(camera_.cam_id) + 
                           " on port " + std::to_string(camera_.onvif_port));
    return true;
}

void OnvifDeviceService::stop() {
    if (!running_) return;

    running_ = false;
    impl_->shutdown();

    if (thread_ && thread_->joinable()) {
        thread_->join();
    }
    thread_.reset();

    Logger::instance().info("ONVIF Device Service stopped for cam " + std::to_string(camera_.cam_id));
}

void OnvifDeviceService::server_thread_func() {
    Logger::instance().debug("ONVIF Device Service thread started for cam " + std::to_string(camera_.cam_id));
    
    while (running_) {
        impl_->run();
    }

    Logger::instance().debug("ONVIF Device Service thread ended for cam " + std::to_string(camera_.cam_id));
}

std::string OnvifDeviceService::handle_soap_request(const std::string& soap_action, const std::string& body) {
    Logger::instance().debug("ONVIF SOAP request: " + soap_action);

    if (soap_action.find("GetDeviceInformation") != std::string::npos) {
        return make_GetDeviceInformation_response();
    } else if (soap_action.find("GetCapabilities") != std::string::npos) {
        return make_GetCapabilities_response();
    }

    // 지원하지 않는 메서드
    return R"(<?xml version="1.0" encoding="UTF-8"?>
<s:Envelope xmlns:s="http://www.w3.org/2003/05/soap-envelope">
  <s:Body>
    <s:Fault>
      <s:Code><s:Value>s:Receiver</s:Value></s:Code>
      <s:Reason><s:Text>Method not supported</s:Text></s:Reason>
    </s:Fault>
  </s:Body>
</s:Envelope>)";
}

std::string OnvifDeviceService::make_GetDeviceInformation_response() {
    std::ostringstream oss;
    oss << R"(<?xml version="1.0" encoding="UTF-8"?>
<s:Envelope xmlns:s="http://www.w3.org/2003/05/soap-envelope" 
            xmlns:tds="http://www.onvif.org/ver10/device/wsdl">
  <s:Body>
    <tds:GetDeviceInformationResponse>
      <tds:Manufacturer>)" << camera_.manufacturer << R"(</tds:Manufacturer>
      <tds:Model>)" << camera_.model << R"(</tds:Model>
      <tds:FirmwareVersion>)" << camera_.firmware_version << R"(</tds:FirmwareVersion>
      <tds:SerialNumber>)" << camera_.serial_number << R"(</tds:SerialNumber>
      <tds:HardwareId>)" << camera_.hardware_id << R"(</tds:HardwareId>
    </tds:GetDeviceInformationResponse>
  </s:Body>
</s:Envelope>)";
    return oss.str();
}

std::string OnvifDeviceService::make_GetCapabilities_response() {
    std::string media_xaddr = camera_.get_media_service_url(host_ip_);
    
    std::ostringstream oss;
    oss << R"(<?xml version="1.0" encoding="UTF-8"?>
<s:Envelope xmlns:s="http://www.w3.org/2003/05/soap-envelope" 
            xmlns:tds="http://www.onvif.org/ver10/device/wsdl"
            xmlns:tt="http://www.onvif.org/ver10/schema">
  <s:Body>
    <tds:GetCapabilitiesResponse>
      <tds:Capabilities>
        <tt:Media>
          <tt:XAddr>)" << media_xaddr << R"(</tt:XAddr>
          <tt:StreamingCapabilities>
            <tt:RTPMulticast>false</tt:RTPMulticast>
            <tt:RTP_TCP>true</tt:RTP_TCP>
            <tt:RTP_RTSP_TCP>true</tt:RTP_RTSP_TCP>
          </tt:StreamingCapabilities>
        </tt:Media>
      </tds:Capabilities>
    </tds:GetCapabilitiesResponse>
  </s:Body>
</s:Envelope>)";
    return oss.str();
}

} // namespace emu
