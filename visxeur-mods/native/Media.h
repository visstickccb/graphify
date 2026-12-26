#pragma once
#include <functional>
#include <string>

// What is playing, from Windows' own media controls (the same source as the volume flyout): Spotify, browsers, players.
// Nothing is polled: Windows calls back when the track or the play state changes.
namespace vmedia
{
struct Track { bool has = false, playing = false; std::string title, artist, app, art; };  // art: the cover as PNG/JPEG bytes, or empty
void start(std::function<void(const Track&)> changed);  // changed() runs on another thread
void stop();
void command(int what);  // 0 previous, 1 play / pause, 2 next
}
