#include "MainFrame.h"
#include <wx/wx.h>

class EmulatorApp : public wxApp {
public:
    virtual bool OnInit() override {
        MainFrame* frame = new MainFrame();
        frame->Show(true);
        return true;
    }
};

wxIMPLEMENT_APP(EmulatorApp);
