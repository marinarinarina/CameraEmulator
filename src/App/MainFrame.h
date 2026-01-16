#pragma once

#include <wx/wx.h>
#include <memory>

namespace emu {
    class VirtualCameraManager;
    class WsDiscovery;
    class RtspServer;
    class OnvifDeviceService;
}

/// @brief 메인 프레임 - 에뮬레이터 제어 UI
class MainFrame : public wxFrame {
public:
    MainFrame();
    ~MainFrame();

private:
    // 이벤트 핸들러
    void OnStart(wxCommandEvent& event);
    void OnStop(wxCommandEvent& event);
    void OnSelectFile(wxCommandEvent& event);
    void OnCameraCountChanged(wxCommandEvent& event);
    void OnClose(wxCloseEvent& event);

    // UI 업데이트
    void UpdateStatus();
    void EnableControls(bool enable);

    // UI 컴포넌트
    wxChoice* m_cameraCountChoice;
    wxTextCtrl* m_sampleFileText;
    wxButton* m_selectFileButton;
    wxButton* m_startButton;
    wxButton* m_stopButton;
    wxTextCtrl* m_statusText;
    wxTextCtrl* m_logText;

    // 에뮬레이터 상태
    bool m_running;
    int m_cameraCount;
    wxString m_sampleFile;

    // 코어 객체들 (RAII)
    std::unique_ptr<emu::VirtualCameraManager> m_cameraManager;
    std::unique_ptr<emu::WsDiscovery> m_wsDiscovery;
    // RTSP/ONVIF 서버들은 카메라별로 생성됨 (vector 관리)

    wxDECLARE_EVENT_TABLE();
};

// 이벤트 ID
enum {
    ID_START = wxID_HIGHEST + 1,
    ID_STOP,
    ID_SELECT_FILE,
    ID_CAMERA_COUNT
};
