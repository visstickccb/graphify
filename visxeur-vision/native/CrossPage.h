#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include "Account.h"

// The "Réticule" tab: the whole VX Cross window (../../visxeur-crosshair/native), with VX Optic's account and without its title bar
struct CrossPage
{
    static std::unique_ptr<CrossPage> create(vx::Account& account, bool still);  // still: no animation
    virtual ~CrossPage() = default;
    virtual juce::Component& component() = 0;
    virtual void accountChanged() = 0;
    virtual void setActive(bool on) = 0;
    virtual bool isOn() const = 0;
    virtual juce::PropertiesFile& settings() = 0;
};
