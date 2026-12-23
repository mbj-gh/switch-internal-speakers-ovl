#define TESLA_INIT_IMPL
#include <tesla.hpp>
#include <switch.h>

class SpeakerGui : public tsl::Gui {
private:
    int m_minVol = 0;
    int m_maxVol = 15;
    int m_curVol = 0;
    bool m_isSpeaker = false;

public:
    SpeakerGui() {
        AudioTarget currentTarget = AudioTarget_Speaker;
        if (R_SUCCEEDED(audctlGetDefaultTarget(&currentTarget))) {
            m_isSpeaker = (currentTarget == AudioTarget_Speaker);
        }
        audctlGetTargetVolumeMin(&m_minVol);
        audctlGetTargetVolumeMax(&m_maxVol);
        if (R_FAILED(audctlGetTargetVolume(&m_curVol, AudioTarget_Speaker))) {
            m_curVol = m_minVol;
        }
    }

    virtual tsl::elm::Element* createUI() override {
        auto frame = new tsl::elm::OverlayFrame("Internal Speakers", "Docked Audio Routing");
        auto list = new tsl::elm::List();

        list->addItem(new tsl::elm::CategoryHeader("Audio Output"));

        auto speakerToggle = new tsl::elm::ToggleListItem("Force Internal Speakers", m_isSpeaker);
        speakerToggle->setStateChangedListener([this](bool state) {
            if (state) {
                audctlSetDefaultTarget(AudioTarget_Speaker, 0, 0);
                m_isSpeaker = true;
            } else {
                // Switch back to HDMI/TV output when docked
                audctlSetDefaultTarget(AudioTarget_Hdmi, 0, 0);
                m_isSpeaker = false;
            }
        });
        list->addItem(speakerToggle);

        list->addItem(new tsl::elm::CategoryHeader("Speaker Volume"));

        auto volSlider = new tsl::elm::TrackBar("\uE13C");
        volSlider->setProgress((u8)((m_curVol - m_minVol) * 100 / (m_maxVol - m_minVol)));
        volSlider->setValueChangedListener([this](u8 progress) {
            int newVol = m_minVol + (progress * (m_maxVol - m_minVol) + 50) / 100;
            if (newVol != m_curVol) {
                m_curVol = newVol;
                audctlSetTargetVolume(AudioTarget_Speaker, m_curVol);
            }
        });
        list->addItem(volSlider);

        list->addItem(new tsl::elm::CustomDrawer([](tsl::gfx::Renderer* renderer, s32 x, s32 y, s32 w, s32 h) {
            renderer->drawString("Note: Undocking resets speaker routing.", false, x + 20, y + 30, 16, renderer->a(tsl::style::color::ColorDescription));
        }), 50);

        frame->setContent(list);
        return frame;
    }
};

class SpeakerOverlay : public tsl::Overlay {
public:
    virtual void initServices() override {
        audctlInitialize();
    }

    virtual void exitServices() override {
        audctlExit();
    }

    virtual std::unique_ptr<tsl::Gui> loadInitialGui() override {
        return initially<SpeakerGui>();
    }
};

int main(int argc, char** argv) {
    return tsl::loop<SpeakerOverlay>(argc, argv);
}
