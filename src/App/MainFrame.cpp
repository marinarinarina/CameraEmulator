#include "MainFrame.h"
#include "../Core/VirtualCameraManager.h"
#include "../Core/WsDiscovery.h"
#include "../Core/RtspServer.h"
#include "../Core/OnvifDeviceService.h"
#include "../Core/Logger.h"
#include "../Core/PortPlan.h"

wxBEGIN_EVENT_TABLE(MainFrame, wxFrame)
    EVT_BUTTON(ID_START, MainFrame::OnStart)
    EVT_BUTTON(ID_STOP, MainFrame::OnStop)
    EVT_BUTTON(ID_SELECT_FILE, MainFrame::OnSelectFile)
    EVT_CHOICE(ID_CAMERA_COUNT, MainFrame::OnCameraCountChanged)
    EVT_CLOSE(MainFrame::OnClose)
wxEND_EVENT_TABLE()

MainFrame::MainFrame()
    : wxFrame(nullptr, wxID_ANY, "RTSP/ONVIF Camera Emulator", 
              wxDefaultPosition, wxSize(700, 600)),
      m_running(false),
      m_cameraCount(16)
{
    // 메인 패널
    wxPanel* panel = new wxPanel(this);
    wxBoxSizer* mainSizer = new wxBoxSizer(wxVERTICAL);

    // === 설정 영역 ===
    wxStaticBoxSizer* configBox = new wxStaticBoxSizer(wxVERTICAL, panel, "Configuration");
    
    // 카메라 개수 선택
    wxBoxSizer* countSizer = new wxBoxSizer(wxHORIZONTAL);
    countSizer->Add(new wxStaticText(panel, wxID_ANY, "Camera Count:"), 
                    0, wxALIGN_CENTER_VERTICAL | wxRIGHT, 10);
    
    wxArrayString choices;
    choices.Add("16");
    choices.Add("32");
    choices.Add("64");
    choices.Add("128");
    m_cameraCountChoice = new wxChoice(panel, ID_CAMERA_COUNT, wxDefaultPosition, 
                                       wxDefaultSize, choices);
    m_cameraCountChoice->SetSelection(0); // 기본 16
    countSizer->Add(m_cameraCountChoice, 1, wxEXPAND);
    configBox->Add(countSizer, 0, wxEXPAND | wxALL, 5);

    // 샘플 파일 선택
    wxBoxSizer* fileSizer = new wxBoxSizer(wxHORIZONTAL);
    fileSizer->Add(new wxStaticText(panel, wxID_ANY, "Sample File:"), 
                   0, wxALIGN_CENTER_VERTICAL | wxRIGHT, 10);
    m_sampleFileText = new wxTextCtrl(panel, wxID_ANY, "", 
                                      wxDefaultPosition, wxDefaultSize, wxTE_READONLY);
    fileSizer->Add(m_sampleFileText, 1, wxEXPAND | wxRIGHT, 5);
    m_selectFileButton = new wxButton(panel, ID_SELECT_FILE, "Browse...");
    fileSizer->Add(m_selectFileButton, 0);
    configBox->Add(fileSizer, 0, wxEXPAND | wxALL, 5);

    mainSizer->Add(configBox, 0, wxEXPAND | wxALL, 10);

    // === 제어 버튼 ===
    wxBoxSizer* buttonSizer = new wxBoxSizer(wxHORIZONTAL);
    m_startButton = new wxButton(panel, ID_START, "Start Emulator");
    m_stopButton = new wxButton(panel, ID_STOP, "Stop Emulator");
    m_stopButton->Enable(false);
    
    buttonSizer->Add(m_startButton, 1, wxRIGHT, 5);
    buttonSizer->Add(m_stopButton, 1);
    mainSizer->Add(buttonSizer, 0, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, 10);

    // === 상태 표시 ===
    wxStaticBoxSizer* statusBox = new wxStaticBoxSizer(wxVERTICAL, panel, "Status");
    m_statusText = new wxTextCtrl(panel, wxID_ANY, "Ready", 
                                  wxDefaultPosition, wxSize(-1, 60), 
                                  wxTE_MULTILINE | wxTE_READONLY);
    statusBox->Add(m_statusText, 1, wxEXPAND | wxALL, 5);
    mainSizer->Add(statusBox, 0, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, 10);

    // === 로그 영역 ===
    wxStaticBoxSizer* logBox = new wxStaticBoxSizer(wxVERTICAL, panel, "Log");
    m_logText = new wxTextCtrl(panel, wxID_ANY, "", 
                               wxDefaultPosition, wxDefaultSize, 
                               wxTE_MULTILINE | wxTE_READONLY);
    logBox->Add(m_logText, 1, wxEXPAND | wxALL, 5);
    mainSizer->Add(logBox, 1, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, 10);

    panel->SetSizer(mainSizer);

    // 로그 설정
    emu::Logger::instance().set_log_file("emulator.log");
    emu::Logger::instance().info("Application started");
}

MainFrame::~MainFrame() {
    if (m_running) {
        OnStop(wxCommandEvent());
    }
}

void MainFrame::OnStart(wxCommandEvent& event) {
    // 샘플 파일 검증
    if (m_sampleFile.IsEmpty()) {
        wxMessageBox("Please select a sample video file first.", "Error", 
                     wxOK | wxICON_ERROR, this);
        return;
    }

    m_running = true;
    EnableControls(false);

    // 카메라 매니저 생성
    emu::PortPlan plan(8000, 8500);
    m_cameraManager = std::make_unique<emu::VirtualCameraManager>(plan);
    m_cameraManager->create_cameras(m_cameraCount);

    // WS-Discovery 시작
    std::string host_ip = "127.0.0.1"; // TODO: 실제 IP 얻기
    m_wsDiscovery = std::make_unique<emu::WsDiscovery>(*m_cameraManager, host_ip);
    m_wsDiscovery->start();

    // TODO: 각 카메라별 RTSP/ONVIF 서버 시작

    emu::Logger::instance().info("Emulator started with " + std::to_string(m_cameraCount) + " cameras");
    m_logText->AppendText("Emulator started\n");
    UpdateStatus();
}

void MainFrame::OnStop(wxCommandEvent& event) {
    if (!m_running) return;

    // 서버들 정지
    m_wsDiscovery.reset();
    m_cameraManager.reset();

    m_running = false;
    EnableControls(true);

    emu::Logger::instance().info("Emulator stopped");
    m_logText->AppendText("Emulator stopped\n");
    UpdateStatus();
}

void MainFrame::OnSelectFile(wxCommandEvent& event) {
    wxFileDialog dialog(this, "Select Sample Video File", "", "",
                       "Video files (*.mp4;*.h264;*.mkv)|*.mp4;*.h264;*.mkv|All files (*.*)|*.*",
                       wxFD_OPEN | wxFD_FILE_MUST_EXIST);

    if (dialog.ShowModal() == wxID_OK) {
        m_sampleFile = dialog.GetPath();
        m_sampleFileText->SetValue(m_sampleFile);
        emu::Logger::instance().info("Sample file selected: " + m_sampleFile.ToStdString());
    }
}

void MainFrame::OnCameraCountChanged(wxCommandEvent& event) {
    wxString sel = m_cameraCountChoice->GetStringSelection();
    long count;
    if (sel.ToLong(&count)) {
        m_cameraCount = static_cast<int>(count);
        emu::Logger::instance().debug("Camera count changed to: " + std::to_string(m_cameraCount));
    }
}

void MainFrame::OnClose(wxCloseEvent& event) {
    if (m_running) {
        OnStop(wxCommandEvent());
    }
    event.Skip();
}

void MainFrame::UpdateStatus() {
    wxString status;
    if (m_running) {
        status = wxString::Format(
            "Running\n"
            "Cameras: %d\n"
            "ONVIF Ports: %d - %d\n"
            "RTSP Ports: %d - %d",
            m_cameraCount,
            8000 + 1, 8000 + m_cameraCount,
            8500 + 1, 8500 + m_cameraCount
        );
    } else {
        status = "Stopped";
    }
    m_statusText->SetValue(status);
}

void MainFrame::EnableControls(bool enable) {
    m_cameraCountChoice->Enable(enable);
    m_selectFileButton->Enable(enable);
    m_startButton->Enable(enable);
    m_stopButton->Enable(!enable);
}
