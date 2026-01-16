#include "WsDiscovery.h"
#include "Logger.h"
#include <sstream>

namespace emu {

constexpr uint16_t WS_DISCOVERY_PORT = 3702;

// UDP 서버 pimpl
class WsDiscovery::Impl {
public:
    Impl() {}
    ~Impl() {}

    bool setup() {
        // TODO: UDP 소켓 생성 및 3702 바인드
        // - 멀티캐스트 그룹 가입 (239.255.255.250)
        Logger::instance().info("WS-Discovery UDP server setup on port " + std::to_string(WS_DISCOVERY_PORT));
        return true;
    }

    void run() {
        // TODO: UDP 패킷 수신 대기
        // - Probe 요청 파싱
        // - 각 카메라에 대해 ProbeMatch 응답 전송
        Logger::instance().debug("WS-Discovery waiting for Probe requests");
    }

    void shutdown() {
        Logger::instance().info("WS-Discovery shutdown");
    }
};

WsDiscovery::WsDiscovery(VirtualCameraManager& camera_mgr, const std::string& host_ip)
    : camera_mgr_(camera_mgr), host_ip_(host_ip), impl_(std::make_unique<Impl>())
{
}

WsDiscovery::~WsDiscovery() {
    stop();
}

bool WsDiscovery::start() {
    if (running_) {
        Logger::instance().warning("WS-Discovery already running");
        return false;
    }

    if (!impl_->setup()) {
        Logger::instance().error("Failed to setup WS-Discovery");
        return false;
    }

    running_ = true;
    thread_ = std::make_unique<std::thread>(&WsDiscovery::server_thread_func, this);

    Logger::instance().info("WS-Discovery started");
    return true;
}

void WsDiscovery::stop() {
    if (!running_) return;

    running_ = false;
    impl_->shutdown();

    if (thread_ && thread_->joinable()) {
        thread_->join();
    }
    thread_.reset();

    Logger::instance().info("WS-Discovery stopped");
}

void WsDiscovery::server_thread_func() {
    Logger::instance().debug("WS-Discovery thread started");
    
    while (running_) {
        impl_->run();
    }

    Logger::instance().debug("WS-Discovery thread ended");
}

std::string WsDiscovery::make_probe_match_response(const VirtualCamera& camera) {
    std::string xaddr = camera.get_device_service_url(host_ip_);
    
    std::ostringstream oss;
    oss << R"(<?xml version="1.0" encoding="UTF-8"?>
<s:Envelope xmlns:s="http://www.w3.org/2003/05/soap-envelope"
            xmlns:a="http://schemas.xmlsoap.org/ws/2004/08/addressing"
            xmlns:d="http://schemas.xmlsoap.org/ws/2005/04/discovery"
            xmlns:dn="http://www.onvif.org/ver10/network/wsdl">
  <s:Header>
    <a:Action>http://schemas.xmlsoap.org/ws/2005/04/discovery/ProbeMatches</a:Action>
    <a:MessageID>)" << camera.uuid << R"(_msg</a:MessageID>
    <a:RelatesTo>uuid:probe-request</a:RelatesTo>
    <a:To>http://schemas.xmlsoap.org/ws/2004/08/addressing/role/anonymous</a:To>
  </s:Header>
  <s:Body>
    <d:ProbeMatches>
      <d:ProbeMatch>
        <a:EndpointReference>
          <a:Address>)" << camera.uuid << R"(</a:Address>
        </a:EndpointReference>
        <d:Types>dn:NetworkVideoTransmitter</d:Types>
        <d:Scopes>onvif://www.onvif.org/type/video_encoder</d:Scopes>
        <d:XAddrs>)" << xaddr << R"(</d:XAddrs>
        <d:MetadataVersion>1</d:MetadataVersion>
      </d:ProbeMatch>
    </d:ProbeMatches>
  </s:Body>
</s:Envelope>)";
    return oss.str();
}

} // namespace emu
