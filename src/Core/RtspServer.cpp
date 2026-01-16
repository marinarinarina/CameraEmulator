#include "RtspServer.h"
#include "Logger.h"
#include <iostream>

// live555 헤더들
// #include <liveMedia.hh>
// #include <BasicUsageEnvironment.hh>
// #include <GroupsockHelper.hh>

namespace emu {

// live555 pimpl 구현
class RtspServer::Impl {
public:
    Impl() {}
    ~Impl() {}

    bool setup(uint16_t port, const std::string& sample_file) {
        // TODO: live555 초기화
        // - UsageEnvironment 생성
        // - RTSPServer 생성 (포트 바인드)
        // - ServerMediaSession 2개 생성 (/stream1, /stream2)
        // - 각 세션에 H264VideoFileServerMediaSubsession 추가
        // - 샘플 파일을 루프 재생하도록 설정

        Logger::instance().info("RTSP Server impl setup on port " + std::to_string(port));
        return true; // 임시
    }

    void run() {
        // TODO: live555 이벤트 루프 실행
        // taskScheduler->doEventLoop(&watch_var);
        Logger::instance().info("RTSP Server event loop running");
    }

    void shutdown() {
        // TODO: live555 종료
        // watch_var = 1; // 이벤트 루프 종료 신호
        Logger::instance().info("RTSP Server shutdown");
    }
};

RtspServer::RtspServer(const VirtualCamera& camera, const std::string& sample_file)
    : camera_(camera), sample_file_(sample_file), impl_(std::make_unique<Impl>())
{
}

RtspServer::~RtspServer() {
    stop();
}

bool RtspServer::start() {
    if (running_) {
        Logger::instance().warning("RTSP Server already running for cam " + std::to_string(camera_.cam_id));
        return false;
    }

    if (!impl_->setup(camera_.rtsp_port, sample_file_)) {
        Logger::instance().error("Failed to setup RTSP Server for cam " + std::to_string(camera_.cam_id));
        return false;
    }

    running_ = true;
    thread_ = std::make_unique<std::thread>(&RtspServer::server_thread_func, this);

    Logger::instance().info("RTSP Server started for cam " + std::to_string(camera_.cam_id) + 
                           " on port " + std::to_string(camera_.rtsp_port));
    return true;
}

void RtspServer::stop() {
    if (!running_) return;

    running_ = false;
    impl_->shutdown();

    if (thread_ && thread_->joinable()) {
        thread_->join();
    }
    thread_.reset();

    Logger::instance().info("RTSP Server stopped for cam " + std::to_string(camera_.cam_id));
}

void RtspServer::server_thread_func() {
    Logger::instance().debug("RTSP Server thread started for cam " + std::to_string(camera_.cam_id));
    
    while (running_) {
        impl_->run();
    }

    Logger::instance().debug("RTSP Server thread ended for cam " + std::to_string(camera_.cam_id));
}

} // namespace emu
