#pragma once

// The one layout of the front end (P13 3.2): the windows of the screens and the popup modals.
#include "imgui.h"

namespace eos::imgui {

inline constexpr float kTopBarHeight = 84.0f;
inline constexpr float kStatusBarHeight = 28.0f;

// A window fixed in place: the top bar, the status bar and the pages between them.
inline constexpr ImGuiWindowFlags kFixedWindowFlags = ImGuiWindowFlags_NoTitleBar |
    ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoCollapse |
    ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoBringToFrontOnFocus;
// A window that fills the display: Title and New Game.
inline constexpr ImGuiWindowFlags kFullWindowFlags = ImGuiWindowFlags_NoDecoration |
    ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoSavedSettings |
    ImGuiWindowFlags_NoBringToFrontOnFocus;
// Every modal; a caller may add to them.
inline constexpr ImGuiWindowFlags kModalFlags = ImGuiWindowFlags_NoCollapse |
    ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoSavedSettings;

// The fixed window between the top bar and the status bar. End it with endPage().
void beginPage(const char *name);
// The window over the whole display. End it with endPage().
void beginFullWindow(const char *name);
void endPage();

// A centred popup modal that follows the caller's state: `open` is `ui.modal == Modal::X`.
// Opens the popup when open is true and it is not open yet, closes it when open is false.
// Call it outside every window, every frame. Returns true when the body is to be drawn, and
// only then call endModal(). A size.y of 0 fits the height to the content, up to 90% of the
// display.
bool beginModal(const char *title, ImVec2 size, bool open, ImGuiWindowFlags flags = 0);
void endModal();

} // namespace eos::imgui
