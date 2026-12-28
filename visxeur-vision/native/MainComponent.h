#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_gui_extra/juce_gui_extra.h>
#include "Display.h"
#include "Theme.h"
#include "Flags.h"
#include "Skins.h"
#include "Glass.h"
#include "Forum.h"
#include "Account.h"
#include "AccountSheet.h"
#include "Backup.h"
#include "Clips.h"
#include "CulpritView.h"
#include "Killcam.h"
#include "Live.h"
#include "Presence.h"
#include "Wheel.h"
#include "Cs2.h"

namespace ui
{
struct Editor;
struct ProfilesPanel;
struct CrossPage;
struct Preview;
struct FilterCard;
struct VisionCard;
struct BlindCard;
struct SightPage;
struct LookPage;
struct WeekPage;
struct NewsPage;
struct GuidePage;
struct KeysPage;
struct NavButton;
struct ResolutionPage;
struct PointerPage;
struct PerformancePage;
struct GamesPage;
struct Game;
struct ClipsPage;
struct LivePage;
struct MacrosPage;
struct Sounds;
struct PageIn;
juce::Image smallLogo();  // kept in ordinary memory: a picture of the graphics card's would hold on to it
}

// Root component: own title bar, pages in the left bar; the filter page has the profiles on top, the before / after picture, and the sliders.
struct FluidTest;

class MainComponent : public juce::Component, public juce::FileDragAndDropTarget, private juce::Timer
{
public:
    MainComponent();
    ~MainComponent() override;
    void playAlone();  // "--fluid-test"
    void micIsBack();

    void paint(juce::Graphics&) override;
    void resized() override;
    void parentHierarchyChanged() override { if (isShowing()) windowShown(true); }  // made again in an open window (ui::remake)
    void mouseDown(const juce::MouseEvent&) override;
    void mouseDrag(const juce::MouseEvent&) override;
    void mouseDoubleClick(const juce::MouseEvent&) override;
    bool keyPressed(const juce::KeyPress&) override;
    bool isInterestedInFileDrag(const juce::StringArray&) override;
    void fileDragEnter(const juce::StringArray&, int, int) override;
    void fileDragExit(const juce::StringArray&) override;
    void filesDropped(const juce::StringArray&, int, int) override;
    void windowShown(bool on);  // on the screen, or in the tray or the taskbar
    std::unique_ptr<juce::Component> leaving;  // the window as it was before a change of look (ui::remake)

private:
    void timerCallback() override;
    bool startAgain(const juce::File& me, const juce::String& how);
    void changed(int id, float value);
    void select(const juce::String& name);
    void setActive(bool on);
    void apply();
    void flush();
    void send();
    std::map<juce::String, vv::Values> wanted() const;
    void glide();
    void follow();
    void watchLight();
    void setVision(bool on);
    void openSight();
    void openNews(bool newcomer);
    void reskin();
    void openGuide();
    float reach() const;
    void showPreview();
    void shareLook();
    void askUnlock();
    void cutHdr(const juce::StringArray& screens);
    void giveHdrBack();
    void offerHdr(const juce::StringArray& screens);
    void whyNothing();
    void tellLinked();
    void hideToTray();
    void showWindow();
    void trayMenu();
    void watchGames();
    void askFps();
    void startFps();
    void stopFps(const juce::String& why = {});
    void seeGame();
    void offerProfile();
    int playedMinutes() const;  // over the last month
    void tellDiscord();
    void showOnDiscord(bool on);
    void openWeek();
    const juce::Image& scene(bool dark);
    juce::Image halfThrough(const vv::Values& v);
    juce::Image thumbnail(const juce::var& settings);
    void savePicture(const juce::Image& img, const juce::String& name);
    juce::StringArray devices() const;
    void appear(juce::Component& c);
    void showScreens();
    void monitorMenu();
    // game: tried for that one, then the screen goes back to what it was; kept: the player sees it fine
    void changeMode(const juce::String& device, vv::Mode m, bool forGood = false, const juce::String& game = {}, std::function<void()> kept = {});
    void goBack(const juce::String& device, vv::Mode before);
    void pickFor(int what, const ui::Game& game, juce::Component& from);  // the "Jeux" page: its filter, its crosshair or its resolution
    void addGame();
    void gameMode(const juce::String& exe);
    void saveGameModes();
    void saveGameDpis();
    void gameDpi(int wanted);
    void watchMouse();
    void modeChanged();
    void scale(const juce::String& device);
    void reviewPanel();
    void updateRecorder();
    void replay();
    void saveClip(bool alone = false, const juce::String& what = {});  // what: the moment it shows, when the game says it
    void hearCs2();
    void cs2Streak(int kills);
    void renameClip(const juce::File& f);
    void shareClip(const juce::File& f);
    vv::Values clipLook(const juce::File& f) const;
    void colouredClip(const juce::String& line);  // "saturation hue<tab>file": what Windows already put in its pictures
    void makeReel(const juce::File& f, bool vertical);
    void editClip(const juce::File& f);
    void bestOf();
    void bestOfMatch();
    void sendClip(const juce::File& f, const juce::String& title);
    bool sending = false;
    void addMenu();
    void profileMenu(const juce::String& name);
    void exportProfile(const juce::String& name);
    void importProfile();
    juce::String adopt(const juce::String& name, const juce::var& settings);
    void shareMenu();
    void share(int which);
    void makeCode();
    void useCode();
    void makePoster();
    void savePoster();
    void exportObs();
    void setBlind(int kind);
    int blind() const;
    void importShots(std::function<void()> then = {});
    void selectTab(int index);
    void applyAccount();
    void gate();
    void insist();
    void accountMenu();
    void askPremium(const juce::String& why, int tier = 2);
    void renameDeed(const juce::String& from, const juce::String& to);
    void forumRefresh();
    void forumShare();
    void forumInstall(int id, const juce::String& title, const juce::String& exe = {});
    void forumDelete(int id, const juce::String& title);
    void checkUpdate(bool manual);
    void showUpdate();
    void tellUpdate();
    void downloadUpdate(const juce::String& url, const juce::String& version);
    void installUpdate(const juce::String& url, bool quiet);
    bool unseen() const;
    vv::Values allowed() const;
    vv::Values effective() const;
    float strengthOf(const juce::String& name) const;
    void setStrength(float s);
    struct Step { juce::String profile; vv::Values values, custom; float strength; };
    Step now() const;
    void remember();
    void undo(bool back = true);
    ui::LookPage* openLook();
    void readProfile(const juce::File& f);
    void renameProfile(const juce::String& name);
    bool addShots(const juce::Array<juce::File>& files);
    float colourCap() const;
    juce::String premiumPerk() const;
    juce::StringArray names() const;
    vv::Values valuesOf(const juce::String& name) const;
    std::pair<juce::String, vv::Values>* findUser(const juce::String& name);
    void save();
    void speak(bool english);
    void toggleMaximise();
    void dialog(const juce::String& title, const juce::String& message, const juce::StringArray& buttons,
                std::function<void(int, const juce::StringArray&)> done = {},
                const std::vector<std::pair<juce::String, juce::String>>& fields = {}, int timeoutMs = 0);

    vv::Display display;
    std::unique_ptr<juce::PropertiesFile> props;
    std::unique_ptr<vx::Account> account;  // the Visxeur account, shared with Visxeur Audio: same site, same Premium role
    vv::Values values, custom;                                // custom: the "Personnalisé" profile
    std::vector<std::pair<juce::String, vv::Values>> user;    // profiles made with "+" or imported
    juce::String selected;
    std::map<juce::String, float> strengths;                  // how strong each profile is, those under 100 % only
    std::vector<Step> past, future;                           // for Ctrl + Z and Ctrl + Y
    double lastChange = 0;
    bool undoing = false;
    juce::String inFront, playing, playingExe;                // the full screen window, and the game it is
    double looked = 0, unsaved = 0;                           // when that was last checked; seconds not written yet
    std::map<juce::String, std::map<juce::String, int>> played;  // seconds by day, then by game (ui::Played)
    std::pair<juce::String, juce::String> offered;            // game and exe whose official profile is still to be offered
    std::array<juce::Image, 2> scenes;                        // small pictures for the forum and the games: by day, in the dark
    juce::StringArray met;                                    // games whose official profile was already offered
    struct { juce::String exe, name; std::vector<juce::File> clips; bool making = false; } match;  // the last game played, and what was kept of it
    std::unique_ptr<ui::Killcam> killcam;                     // over the game: the last seconds again, slowed
    std::unique_ptr<ui::BestCard> bestCard;                   // on the screen once the game is closed: its best-of
    std::unique_ptr<ui::CulpritCard> culpritCard;             // the same: what got in its way
    std::unique_ptr<vv::Presence> discord;                    // the player's Discord profile says what they play, if they want
    juce::String onDiscord;                                   // the game it says
    juce::int64 discordSince = 0, discordSeen = 0;            // when that game began, and was last in front
    juce::StringArray resizedScreens;                         // screens whose resolution we changed, put back on exit
    juce::StringArray monitorsOff;                            // device names of the screens left out
    bool askedUnlock = false, previewDirty = true, askedCap = false, askedLinked = false, askedHdr = false;
    juce::StringArray hdrCut;                                 // screens whose HDR the filter turned off (kept in the settings: a crash must not lose it)
    bool active = false;                                      // the filter as the user wants it; on the screen it fades in and out
    std::map<juce::String, vv::Values> lit;                   // what each screen has now, on its way to wanted()
    std::map<juce::String, vv::Matrix> inked;                 // the colours each screen has
    juce::TimedCallback light { [this] { follow(); } };       // only while something moves
    double moved = 0;                                         // time of the last step
    bool settling = false, refused = false;                   // a new filter is on its way; Windows softened one while in a game
    // Vision auto
    vv::Adapt adapt;
    juce::String gameScreen;                                  // the screen of the game, the only one whose light moves
    juce::String updateUrl, updateVersion;  // set when GitHub has a newer VX Optic release
    bool updateBusy = false;
    juce::uint32 updateTold = 0;            // when the screen last said so, 0: not yet
    juce::TimedCallback updateTimer { [this] { checkUpdate(false); } };
    juce::TimedCallback refresh { [this] { send(); } };
    juce::TimedCallback saving { [this] { save(); } };        // once the slider has stopped
    ui::Motion preview { *this, [this](float) { showPreview(); return false; } };
    ui::Motion tinting { *this, [this](float) { return retint(); }, true };  // the window going from one profile's colour to the next
    ui::Motion entrance { *this, [this](float seconds)        // what covers the page, fading in
    {
        if (entering == nullptr) return false;
        entering->setAlpha(juce::jmin(1.0f, entering->getAlpha() + seconds / 0.14f));
        return entering->getAlpha() < 1.0f;
    } };
    juce::Component::SafePointer<juce::Component> entering;
    bool retint();
    juce::Colour tintFrom, tintTo;
    double tintSince = 0;
    int ticks = 0;
    juce::String game;      // what fills the screen (vv::fullScreenGame)
    int gameTicks = 1000;   // since that changed

    juce::Image logo, mark;  // mark: at its size in the corner
    juce::Label brand, heading, sub;
    ui::CaptionButton minBtn { ui::CaptionButton::Kind::minimise }, maxBtn { ui::CaptionButton::Kind::maximise },
        closeBtn { ui::CaptionButton::Kind::close };
    ui::Pill power { "", ui::Pill::Look::grad }, screensBtn { "" }, shareBtn { ui::tx("Partager") }, accountBtn { ui::tx("Se connecter"), ui::Pill::Look::grad },
        updateBtn { juce::String::fromUTF8("\u21bb"), ui::Pill::Look::grad };
    std::unique_ptr<juce::Button> soundBtn, undoBtn;
    ui::Flags flags { [this](bool english) { speak(english); } };
    std::unique_ptr<ui::HeadButton> skinBtn, helpBtn, findBtn;
    std::unique_ptr<ui::Rain> rain;            // the "Terminal" theme only, as the two below
    std::unique_ptr<ui::Prompt> prompt;
    std::unique_ptr<ui::Boot> boot;
    void type(const char* french, const char* english, const juce::String& what = {});
    void explain();
    std::unique_ptr<ui::Sounds> sounds;
    std::unique_ptr<ui::PageIn> pageIn;
    int tab = 0;
    static inline int backTo = 0;  // the page to open when the window is made again
    std::unique_ptr<ui::ForumPage> forumPage;
    std::unique_ptr<ui::KeysPage> keysPage;
    std::unique_ptr<ui::ResolutionPage> resolutionPage;
    std::unique_ptr<ui::PointerPage> pointerPage;
    std::unique_ptr<ui::PerformancePage> performancePage;
    std::unique_ptr<ui::GamesPage> gamesPage;
    std::unique_ptr<ui::ClipsPage> clipsPage;
    vv::LiveWindow live;
    std::unique_ptr<ui::LivePage> livePage;
    std::unique_ptr<ui::MacrosPage> macrosPage;
    std::unique_ptr<ui::CrossPage> cross;
    std::unique_ptr<vx::Backup> backup;  // after the two above: it reads both
    vv::Recorder recorder;
    vv::Moments moments;  // of the round of CS2
    int lives = 0;        // in CS2: the replay of a death does not come once back in the game
    std::unique_ptr<vv::Cs2> cs2;
    vv::Eye eye { recorder };
    std::unique_ptr<vv::MatchWatch> watch;                    // while a game runs: what gets in its way
    ui::OneMatch watched;                                     // that game
    juce::String watchedExe;
    void watchMatch();
    void endWatch();
    void matchOver(ui::OneMatch m);
    bool fpsWanted = false;                       // the FPS test starts as soon as a game fills the screen
    std::shared_ptr<std::atomic<bool>> fpsQuit;   // the test under way (null: none), and how to end it
    juce::String fpsGame;
    juce::uint32 autoAt = 0, autoFree = 0;  // clip that saves itself: when (0: nothing heard), and not again before
    vv::ClipSettings recording { 0 };  // what the recorder was started with; 0 s: not started
    juce::String recorderFailed;       // it stopped by itself: not started again until a setting changes
    std::vector<std::unique_ptr<ui::NavButton>> nav;  // left bar, the review button last
    // Shortcuts. loose: a function key or a mouse button works with Maj or Ctrl held too (running, crouching)
    struct Combo { int vk = 0; bool ctrl = false, alt = false, shift = false, loose = false, held = false; };
    std::map<juce::String, Combo> combos;
    juce::TimedCallback keysTimer { [this] { pollKeys(); } };
    ui::Wheel wheel;
    ui::Bubble bubble;
    juce::StringArray slices;              // what each slice of the wheel does, "" for an empty one
    juce::String previous;                 // the profile before this one
    bool comparing = false;                // the "Comparer" key is held: the screen without the filter
    void pollKeys();
    void readKeys();
    void refreshKeyActions();
    std::vector<ui::Deed> deeds() const;
    void find();               // "Chercher", Ctrl + K
    void reveal(int param);    // a slider, wherever it is folded or scrolled
    ui::Deed deedOf(const juce::String& id) const;
    std::vector<ui::Deed> wheelDeeds() const;
    void act(const juce::String& id);
    void tell(const juce::String& id, const juce::String& line);
    void sliceMenu(int slice);
    std::unique_ptr<ui::FilterCard> card;
    std::unique_ptr<ui::VisionCard> vision;
    std::unique_ptr<ui::ProfilesPanel> profiles;
    std::unique_ptr<ui::Editor> editor;
    std::unique_ptr<ui::Preview> shots;
    ui::Scroller editorView;
    std::unique_ptr<juce::FileChooser> chooser;
    std::unique_ptr<juce::SystemTrayIconComponent> tray;
    bool toldTray = false;
    struct GameMode { juce::String device; vv::Mode mode; };
    std::map<juce::String, GameMode> modes;      // game exe (lower case) -> the resolution it is played in, Premium. Of this PC only: its screens have their names
    juce::String modeOn;                         // the game whose resolution is on
    std::map<juce::String, int> dpis;            // game exe -> the DPI of the mouse in it, Premium
    int dpiOn = 0, dpiReal = 0, dpiAgain = 0;    // the DPI a game wants (0: the player's own), the one the mouse took, and when to try again
    bool dpiBusy = false, mouseTold = false;
    GameMode modeNow;
    vv::Mode modeBefore;
    std::map<juce::String, juce::String> games;  // game exe (lower case) -> profile, Premium
    juce::String gameOn, beforeGame;               // game whose profile is on, and the profile it replaced
    bool beforeOn = false;

    std::unique_ptr<juce::TooltipWindow> tips;  // the help bubbles, while the window is on the screen
    juce::ComponentDragger dragger;
    bool dragging = false, maximised = false;
    juce::Rectangle<int> restoreBounds;

    std::unique_ptr<ui::AccountSheet> sheet;  // the account window, while it is open
    std::unique_ptr<ui::SightPage> sight;     // the vision test, while it runs
    std::unique_ptr<ui::GuidePage> guide;     // the first start's questions
    std::unique_ptr<ui::WeekPage> week;       // the play time recap
    std::unique_ptr<ui::LookPage> look;       // "Copier un look"
    std::unique_ptr<ui::NewsPage> news;       // what the last update brought, shown once
    bool newsDue = false;                     // as soon as the window is on screen
    bool knownHere = false;                   // already used on this PC before today's start
    bool barred = false, toldBarred = false;  // no Discord account: only its sign-in page works (gate)
    bool wasOn = false, crossWas = false;     // what to put back once it is there
    static constexpr const char* kNews = "1.25";  // the last news page; to change when there is something worth showing

    friend struct FluidTest;
    std::unique_ptr<FluidTest> fluid;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MainComponent)
};

juce::String pcSelfTest();  // PcTest.h
