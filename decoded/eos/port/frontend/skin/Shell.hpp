#pragma once

#include <initializer_list>
#include <string>

#include "Scene.hpp"

// The frame of the pages outside a game (New Game, Network, Lobby): the bar with the name of the
// page and the foot, at the places where the game has its own.
namespace eos::skin {

struct Bar {
  Box free; // between the name of the page and the right end
  bool back; // its key was pressed
};
// Opens the window of the bar. `back`: the caption of the key at the left, or nullptr for none.
// Draw what else is in it, then call endBar().
Bar beginBar(
    const std::string &title,
    const std::string &note,
    const char *back,
    bool backEnabled = true);
void endBar();

// Opens the window of the foot, with the hints at its right end; `place`: F8 changes the view here.
// Returns what is free of it. End it with endFoot().
Box beginFoot(bool place);
void endFoot();

// A dialog in the middle of the screen, `wide` x `high` px or as much as there is room for, with
// its title at the head. It follows the caller's state: `open` is `ui.modal == Modal::X`. Call it
// outside every window, every frame. Returns true while it is open: draw into `body`, then call
// endDialog().
bool beginDialog(
    const char *id,
    const std::string &title,
    Icon icon,
    float wide,
    float high,
    bool open,
    Box &body);
void endDialog();

// A small dialog at the mouse, `wide` x `high` px, once the pop-up `id` was opened. Returns true
// while it is open: draw into `body`, then call endSmall().
bool beginSmall(
    const char *id,
    const std::string &title,
    Icon icon,
    float wide,
    float high,
    Box &body);
void endSmall();

// The page takes these keys itself, so that they do not move ImGui's keyboard cursor too. Call it
// in every frame in which the page listens to them.
void takeKeys(std::initializer_list<ImGuiKey> keys);

// A dark sheet of glass over the view, for text that has to be read there.
void glass(ImDrawList *draw, const Box &box, float strength = 1.0f);

} // namespace eos::skin
