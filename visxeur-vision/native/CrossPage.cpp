#include "CrossPage.h"
#include "CrossNames.h"
#include "../../visxeur-crosshair/native/MainComponent.cpp"

namespace
{
struct Page : CrossPage
{
    explicit Page(vx::Account& a) : main(&a) {}
    juce::Component& component() override { return main; }
    void accountChanged() override { main.applyAccount(); }
    void setActive(bool on) override { main.setActive(on); }
    bool isOn() const override { return main.isOn(); }
    juce::PropertiesFile& settings() override { return main.settings(); }
    CrossMain main;
};
}

std::unique_ptr<CrossPage> CrossPage::create(vx::Account& account, bool still)
{
    ui::still = still;  // this file has its own copy of Theme.h (CrossNames.h)
    ui::wear();
    ui::look().dress();
    return std::make_unique<Page>(account);
}
