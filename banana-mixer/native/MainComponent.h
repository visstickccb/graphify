#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_gui_extra/juce_gui_extra.h>
#include "Dsp.h"
#include "Soundboard.h"
#include "Listen.h"
#include "Remote.h"
#include "Account.h"
#include "AccountSheet.h"
#include "Backup.h"
#include "Bubble.h"
#include "Theme.h"
#include "Flags.h"
#include "Glass.h"
#include "Forum.h"
#include "Skins.h"
#include "Ears.h"
#include "MicRight.h"
#include "SetupView.h"
#include "WordView.h"

namespace ui
{
struct NavButton;
struct MixPage;
struct FxPage;
struct OutPage;
struct ForumPage;
struct BoardPage;
struct VoicePage;
struct HomePage;
struct EqPage;
class GameSound;
struct RemoteView;
}

// Root component: own title bar (drag, minimise, maximise, close), left bar, pages, audio routing.
// Audio: input -> vx::Mixer -> output device (CABLE Input, which Discord hears as "CABLE Output");
// headphones get the mix only when "S'écouter" is on, through a second device (vx::MonitorOut).
class MainComponent : public juce::AudioAppComponent, private juce::Timer, private juce::ChangeListener
{
public:
    MainComponent();
    ~MainComponent() override;
    juce::String windowState() const;  // saved window position and size, for Main.cpp
    void micIsBack();  // "--mic": started again by micBarred

    void prepareToPlay(int samplesPerBlockExpected, double sampleRate) override;
    void getNextAudioBlock(const juce::AudioSourceChannelInfo& info) override;
    void releaseResources() override {}
    void paint(juce::Graphics&) override;
    void resized() override;
    bool keyPressed(const juce::KeyPress& key) override;
    void mouseDown(const juce::MouseEvent&) override;
    void mouseDrag(const juce::MouseEvent&) override;
    void mouseDoubleClick(const juce::MouseEvent&) override;

    std::unique_ptr<juce::Component> leaving;  // the window as it was before a change of look (ui::Leaving)

private:
    void timerCallback() override;
    void selectTab(int index);
    void toggleMaximise();
    void refreshDeviceLists();
    void applyDevices();
    void openMonitor();
    void pickPhones();
    void pickDevices(bool cable);
    void changeListenerCallback(juce::ChangeBroadcaster*) override;
    void loadSettings();
    void saveSettings();
    void speak(bool english);
    static std::vector<std::pair<juce::String, std::atomic<float>*>> floatParams(vx::Mixer&, std::atomic<float>& boardDb);
    static std::vector<std::pair<juce::String, std::atomic<bool>*>> boolParams(vx::Mixer&);
    void createPages();
    void dress();
    void reskin();
    void resetSettings();
    void applyAccount();
    void gate();
    void insist();
    void balance();
    void accountMenu();
    void askPremium(const juce::String& why, int tier = 2);
    void installCable();
    void watchCable();
    bool takeCable();
    void sayCable(ui::Cable);
    void openSetup();
    void leaveSetup();
    void installApo(bool on);
    void apoInstalled(vx::ApoDone, bool on);
    void reopenSound();
    void watchSound();
    bool there(const juce::String& device, bool input) const;
    void routePcSound(bool force);
    void askEars();
    void micBarred(bool now);
    bool micWorks() const;
    void deviceStatus();
    void homeStatus();
    void homeSounds();
    void dialog(const juce::String& title, const juce::String& message, const juce::StringArray& buttons,
                std::function<void(int, const juce::StringArray&)> done = {},
                const std::vector<std::pair<juce::String, juce::String>>& fields = {});
    juce::var currentConfig();
    void applyConfig(const juce::var& reglages);
    void forumRefresh();
    void forumShare();
    void forumShareSound();
    void forumInstall(int id, const juce::String& title);
    void forumInstallSound(int id, const juce::String& title);
    void forumDelete(int id, const juce::String& title);
    void checkUpdate(bool manual);
    void showUpdate();
    void tellUpdate();
    void downloadUpdate(const juce::String& url, const juce::String& version);
    void installUpdate(const juce::String& url, bool quiet);
    void updateQuietly();
    bool unseen() const;

    // Declared first so the pages that reference them are destroyed after them
    vx::Mixer mixer;
    vx::Soundboard board;
    vx::MonitorOut monitor;
    vx::Take take;
    vx::Memory memory;  // the last 30 seconds of Discord
    vx::Bed bed;        // the music sent into the microphone
    vx::SongEar song { bed };
    std::unique_ptr<juce::PropertiesFile> props;
    std::unique_ptr<vx::WordEar> ear;  // the words that play a sound or put a voice on
    std::unique_ptr<ui::GameSound> game;  // the equalizer of what the PC plays
    std::unique_ptr<vx::Levels> levels;   // "Jeu ou potes"
    std::unique_ptr<vx::Account> account;
    std::unique_ptr<vx::Backup> backup;
    std::unique_ptr<vx::Remote> remote;   // the phone

    std::atomic<bool> barred { false };  // no Discord account: only its sign-in works, and the bare microphone passes (gate)
    std::atomic<bool> mainIsMonitor { false };  // no virtual cable: the output device is the headphones
    double rate = 48000.0;
    int capacity = 0;
    std::vector<float> scratch;
    juce::String monitorDevice;
    float monitorVolume = 1.0f;  // headphone monitor level (0..1), what you hear only
    juce::AudioDeviceManager::AudioDeviceSetup chosen;  // the player's devices: the manager moves to others when Windows hides them for a moment
    bool picked = false;  // chosen comes from the player or from a first start, not from what the manager fell back on

    juce::Label brand;
    ui::Pill listen { ui::tx("S'écouter"), ui::Pill::Look::grad };
    ui::Flags flags { [this](bool english) { speak(english); } };
    ui::HeadButton skinBtn { "palette", ui::tx("Changer de thème") }, helpBtn { "help", ui::tx("À quoi sert cette page ?") }, findBtn { "search", ui::tx("Chercher (Ctrl + K)") };
    std::unique_ptr<ui::Rain> rain;      // "Terminal" only
    std::unique_ptr<ui::Prompt> prompt;
    ui::Pill accountBtn { ui::tx("Se connecter"), ui::Pill::Look::grad };
    ui::Pill updateBtn { juce::String::fromUTF8("↻"), ui::Pill::Look::grad };
    juce::String updateUrl, updateVersion;  // set when GitHub has a newer release
    bool updateBusy = false;
    juce::uint32 updateTold = 0;            // when the screen last said so, 0: not yet
    ui::Bubble bubble;
    juce::TimedCallback updateTimer { [this] { checkUpdate(false); } };
    juce::Image logo;
    std::unique_ptr<juce::SystemTrayIconComponent> tray;  // the mixer keeps running with the window closed
    bool toldTray = false, toldBarred = false;
    int muteKey = 0;           // JUCE key code of the microphone (0 = none)
    static constexpr int kHome = 7;
    enum MicKey { holdToMute, pressToMute, holdToTalk };
    int muteMode = holdToMute;
    bool quiet = false, micDown = false;  // pressToMute: closed by the key now
    juce::uint32 spoke = 0;               // holdToTalk: when the key was last down
    int talked = 0;                       // speaking into a closed microphone: for how long, -1 once it was said
    std::array<std::atomic<float>, 2> heard {};  // the loudest of each input since the last look
    void micKey(bool typing);
    void toggleMic();
    bool both = false;                    // toggleMic closed the second input too
    void micMenu();
    void setMicKey(int code, int mode);
    void find();  // "Chercher", Ctrl + K
    void openRemote();
    void openWord(const juce::String& to, const juce::String& name);
    void wordSaid(const juce::String& to);
    void tellPhone();
    void phoneAsks(const juce::var& what);
    bool muteCapture = false;  // the next key press becomes muteKey
    void showMuteKey();
    ui::CaptionButton minBtn { ui::CaptionButton::Kind::minimise }, maxBtn { ui::CaptionButton::Kind::maximise },
        closeBtn { ui::CaptionButton::Kind::close };
    std::vector<std::unique_ptr<ui::NavButton>> nav;  // left bar
    juce::Label heading, sub;
    std::unique_ptr<ui::MixPage> mixPage;
    std::unique_ptr<ui::FxPage> fxPage;
    std::unique_ptr<ui::OutPage> outPage;
    std::unique_ptr<ui::BoardPage> boardPage;
    std::unique_ptr<ui::VoicePage> voicePage;
    std::unique_ptr<ui::EqPage> eqPage;
    std::unique_ptr<ui::ForumPage> forumPage;
    std::unique_ptr<ui::HomePage> homePage;  // it works the pages above
    std::unique_ptr<ui::RemoteView> remoteView;  // over the page, while it is open
    ui::Pill phoneBtn { ui::tx("Télécommande"), ui::Pill::Look::chan };
    std::unique_ptr<ui::SetupView> setupView;    // the same, for the first steps
    std::unique_ptr<ui::WordView> wordView;      // the same, to teach a word
    ui::Pill setupBtn { ui::tx("Vérifier mon installation"), ui::Pill::Look::chan };
    ui::Cable cable = ui::Cable::missing;
    juce::String micVx;    // Visxeur's microphone as Windows names it, "" without the cable
    vx::MicRight micRight;
    int micBar = 0;        // 0 allowed, 1 Windows refuses the microphone, 2 a bubble said it, 3 the window did
    int deaf = 0;          // how many looks in a row found Discord on another microphone, -1 once it was said
    float micPeak = 0.0f;  // the loudest of the microphone since the last look
    int currentTab = kHome;

    juce::ComponentDragger dragger;
    juce::Rectangle<int> restoreBounds;
    bool maximised = false, dragging = false;
    int cableWatchTicks = 0, ticks = 0;
    bool pcAuto = true;  // put the PC's sound back on the headphones when Windows sends it into CABLE  // > 0 while waiting for "CABLE Input" to appear after the installer ran
    std::atomic<bool> cableBusy { false }, apoBusy { false };
    std::atomic<juce::int64> played { 0 };  // samples since the last look, every 5 s
    double looked = juce::Time::getMillisecondCounterHiRes();
    int lost = -1;                          // how many looks in a row found the devices dead; at the first one they may still be opening
    juce::ThreadPool jobs { 1 };  // last: joined before the rest is destroyed

    std::unique_ptr<juce::TooltipWindow> tips;  // the help bubbles, while the window is on the screen
    std::unique_ptr<ui::AccountSheet> sheet;  // the account window, while it is open

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MainComponent)
};
