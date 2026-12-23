#pragma once

namespace eos::frontend::host {

// Decodes the embedded module and station pictures into textures and turns them on
// (setModuleArtTexture, setStationArtTexture). On failure prints why and leaves them off: the
// station screen then shows plain coloured cells and the progress of a cargo-built station
// without its picture. Call once, with the OpenGL context current.
void loadArt();

} // namespace eos::frontend::host
