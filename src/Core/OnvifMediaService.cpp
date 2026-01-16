#include "OnvifMediaService.h"
#include "Logger.h"
#include <sstream>

namespace emu {

OnvifMediaService::OnvifMediaService(const VirtualCamera& camera, const std::string& host_ip)
    : camera_(camera), host_ip_(host_ip)
{
}

std::string OnvifMediaService::handle_soap_request(const std::string& soap_action, const std::string& body) {
    Logger::instance().debug("ONVIF Media SOAP request: " + soap_action);

    if (soap_action.find("GetProfiles") != std::string::npos) {
        return make_GetProfiles_response();
    } else if (soap_action.find("GetStreamUri") != std::string::npos) {
        // TODO: body에서 ProfileToken 파싱
        std::string profile_token = "profile_main_" + std::to_string(camera_.cam_id); // 임시
        return make_GetStreamUri_response(profile_token);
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

std::string OnvifMediaService::make_GetProfiles_response() {
    std::ostringstream oss;
    oss << R"(<?xml version="1.0" encoding="UTF-8"?>
<s:Envelope xmlns:s="http://www.w3.org/2003/05/soap-envelope" 
            xmlns:trt="http://www.onvif.org/ver10/media/wsdl"
            xmlns:tt="http://www.onvif.org/ver10/schema">
  <s:Body>
    <trt:GetProfilesResponse>
      <trt:Profiles token=")" << camera_.main_profile.token << R"(" fixed="true">
        <tt:Name>)" << camera_.main_profile.name << R"(</tt:Name>
        <tt:VideoEncoderConfiguration>
          <tt:Encoding>)" << camera_.main_profile.encoding << R"(</tt:Encoding>
          <tt:Resolution>
            <tt:Width>)" << camera_.main_profile.width << R"(</tt:Width>
            <tt:Height>)" << camera_.main_profile.height << R"(</tt:Height>
          </tt:Resolution>
          <tt:RateControl>
            <tt:FrameRateLimit>)" << camera_.main_profile.fps << R"(</tt:FrameRateLimit>
            <tt:BitrateLimit>)" << camera_.main_profile.bitrate << R"(</tt:BitrateLimit>
          </tt:RateControl>
        </tt:VideoEncoderConfiguration>
      </trt:Profiles>
      <trt:Profiles token=")" << camera_.sub_profile.token << R"(" fixed="true">
        <tt:Name>)" << camera_.sub_profile.name << R"(</tt:Name>
        <tt:VideoEncoderConfiguration>
          <tt:Encoding>)" << camera_.sub_profile.encoding << R"(</tt:Encoding>
          <tt:Resolution>
            <tt:Width>)" << camera_.sub_profile.width << R"(</tt:Width>
            <tt:Height>)" << camera_.sub_profile.height << R"(</tt:Height>
          </tt:Resolution>
          <tt:RateControl>
            <tt:FrameRateLimit>)" << camera_.sub_profile.fps << R"(</tt:FrameRateLimit>
            <tt:BitrateLimit>)" << camera_.sub_profile.bitrate << R"(</tt:BitrateLimit>
          </tt:RateControl>
        </tt:VideoEncoderConfiguration>
      </trt:Profiles>
    </trt:GetProfilesResponse>
  </s:Body>
</s:Envelope>)";
    return oss.str();
}

std::string OnvifMediaService::make_GetStreamUri_response(const std::string& profile_token) {
    // 토큰으로 Main/Sub 판단
    bool is_main = (profile_token.find("main") != std::string::npos);
    std::string stream_uri = is_main 
        ? camera_.get_rtsp_uri(host_ip_, camera_.main_profile.stream_path)
        : camera_.get_rtsp_uri(host_ip_, camera_.sub_profile.stream_path);

    std::ostringstream oss;
    oss << R"(<?xml version="1.0" encoding="UTF-8"?>
<s:Envelope xmlns:s="http://www.w3.org/2003/05/soap-envelope" 
            xmlns:trt="http://www.onvif.org/ver10/media/wsdl"
            xmlns:tt="http://www.onvif.org/ver10/schema">
  <s:Body>
    <trt:GetStreamUriResponse>
      <trt:MediaUri>
        <tt:Uri>)" << stream_uri << R"(</tt:Uri>
        <tt:InvalidAfterConnect>false</tt:InvalidAfterConnect>
        <tt:InvalidAfterReboot>false</tt:InvalidAfterReboot>
        <tt:Timeout>PT60S</tt:Timeout>
      </trt:MediaUri>
    </trt:GetStreamUriResponse>
  </s:Body>
</s:Envelope>)";
    return oss.str();
}

} // namespace emu
