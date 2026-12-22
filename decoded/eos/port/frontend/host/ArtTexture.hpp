#pragma once

namespace eos::frontend::host {

// Decodes the embedded module pictures into a texture and turns them on
// (setModuleArtTexture). On failure prints why and leaves them off: the station
// grid then shows plain coloured cells. Call once, with the OpenGL context current.
void loadModuleArt();

} // namespace eos::frontend::host
