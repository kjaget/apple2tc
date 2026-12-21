#pragma once

// The OpenGL device: which driver to use, the context, and what to do when the
// GPU device is lost (a driver reset, "TDR"). Only the host uses it.
#include <SDL3/SDL.h>

#include <csignal>

#if defined(__unix__) || defined(__APPLE__)
#include <setjmp.h>
#define EOS_GL_FAULT_GUARD 1
#endif

namespace eos::frontend::host {

// Under WSL2/WSLg the only hardware OpenGL is Mesa's d3d12 driver, and there
// eos-modern ends in a GPU timeout after seconds to minutes (see README). So
// before SDL loads OpenGL this picks Mesa's software rasterizer (llvmpipe) when
// running under WSL, unless EOS_GL says otherwise:
//   EOS_GL=gpu       use the default (hardware) driver everywhere
//   EOS_GL=software  use llvmpipe everywhere
// A GALLIUM_DRIVER or LIBGL_ALWAYS_SOFTWARE already set is left alone.
// Call before SDL_Init. Prints the choice when it changes the default.
void chooseGlDriver();

// An OpenGL 3.3 core context. Asks for a robust context that reports a device
// reset (GL_ARB_robustness, lose-context-on-reset) and falls back to a plain
// one when the driver offers none.
SDL_GLContext createGlContext(SDL_Window *window);

// GL_GUILTY/INNOCENT/UNKNOWN_CONTEXT_RESET when the context reports a device
// reset, 0 otherwise (also when the driver cannot report one).
unsigned graphicsResetStatus();
const char *resetStatusName(unsigned status);

// The fault guard. Mesa's d3d12 driver faults inside
// SDL_GL_SwapWindow once the device is removed (measured under gdb: SIGSEGV in
// swrast_dri.so from glXSwapBuffers). While armed, a SIGSEGV or SIGBUS jumps
// back to the sigsetjmp in main (gGlFaultJump), which saves what it can and
// exits; a fault outside the armed region still crashes as usual. Arm and
// disarm with plain assignments (no RAII: the jump skips destructors), and
// keep only trivially destructible objects alive inside the armed region.
// Without POSIX signals (Windows) installGlFaultGuard does nothing.
#ifdef EOS_GL_FAULT_GUARD
extern sigjmp_buf gGlFaultJump;
#endif
extern volatile std::sig_atomic_t gGlFaultArmed;
void installGlFaultGuard();

} // namespace eos::frontend::host
