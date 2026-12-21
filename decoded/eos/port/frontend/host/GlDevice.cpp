#include "GlDevice.hpp"

#include <SDL3/SDL_opengl.h>

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <initializer_list>

#ifdef EOS_GL_FAULT_GUARD
#include <unistd.h>
#endif

namespace eos::frontend::host {

namespace {

using ResetStatusFn = GLenum(APIENTRY *)();
ResetStatusFn gResetStatus = nullptr;

bool envSet(const char *name) {
  const char *value = std::getenv(name);
  return value != nullptr && *value != '\0';
}

bool underWsl() {
#ifdef EOS_GL_FAULT_GUARD
  return envSet("WSL_DISTRO_NAME") || access("/proc/sys/fs/binfmt_misc/WSLInterop", F_OK) == 0;
#else
  return false;
#endif
}

void useSoftwareGl() {
#ifdef EOS_GL_FAULT_GUARD
  setenv("GALLIUM_DRIVER", "llvmpipe", 1);
#endif
}

#ifdef EOS_GL_FAULT_GUARD
extern "C" void onGlFault(int sig) {
  if (gGlFaultArmed != 0) {
    gGlFaultArmed = 0;
    siglongjmp(gGlFaultJump, sig);
  }
  std::signal(sig, SIG_DFL);
  std::raise(sig);
}
#endif

} // namespace

#ifdef EOS_GL_FAULT_GUARD
sigjmp_buf gGlFaultJump;
#endif
volatile std::sig_atomic_t gGlFaultArmed = 0;

void chooseGlDriver() {
  const char *choice = std::getenv("EOS_GL");
  if (choice != nullptr && std::strcmp(choice, "software") == 0) {
    useSoftwareGl();
    return;
  }
  if (choice != nullptr && *choice != '\0')
    return; // "gpu", or anything else: the system default
  if (!underWsl() || envSet("GALLIUM_DRIVER") || envSet("LIBGL_ALWAYS_SOFTWARE"))
    return;
  useSoftwareGl();
  std::fprintf(
      stderr,
      "WSL: using software OpenGL (llvmpipe), since the d3d12 GPU driver times out; "
      "EOS_GL=gpu uses the GPU\n");
}

SDL_GLContext createGlContext(SDL_Window *window) {
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_FLAGS, SDL_GL_CONTEXT_ROBUST_ACCESS_FLAG);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_RESET_NOTIFICATION, SDL_GL_CONTEXT_RESET_LOSE_CONTEXT);
  SDL_GLContext gl = SDL_GL_CreateContext(window);
  if (gl == nullptr) {
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_FLAGS, 0);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_RESET_NOTIFICATION, SDL_GL_CONTEXT_RESET_NO_NOTIFICATION);
    gl = SDL_GL_CreateContext(window);
  }
  if (gl == nullptr)
    return nullptr;
  SDL_GL_MakeCurrent(window, gl);
  // GL 4.5 core, then the ARB and KHR extensions.
  for (const char *name :
       {"glGetGraphicsResetStatus", "glGetGraphicsResetStatusARB", "glGetGraphicsResetStatusKHR"}) {
    gResetStatus = reinterpret_cast<ResetStatusFn>(SDL_GL_GetProcAddress(name));
    if (gResetStatus != nullptr)
      break;
  }
  return gl;
}

unsigned graphicsResetStatus() {
  return gResetStatus != nullptr ? gResetStatus() : 0;
}

const char *resetStatusName(unsigned status) {
  switch (status) {
  case 0:
    return "none";
  case 0x8253:
    return "guilty (this context caused it)";
  case 0x8254:
    return "innocent (another context caused it)";
  case 0x8255:
    return "unknown cause";
  default:
    return "unrecognised";
  }
}

void installGlFaultGuard() {
#ifdef EOS_GL_FAULT_GUARD
  struct sigaction action {};
  action.sa_handler = onGlFault;
  sigemptyset(&action.sa_mask);
  action.sa_flags = SA_NODEFER;
  sigaction(SIGSEGV, &action, nullptr);
  sigaction(SIGBUS, &action, nullptr);
#endif
}

} // namespace eos::frontend::host
