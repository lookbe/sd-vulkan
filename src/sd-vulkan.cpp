#include "stable-diffusion.h"
#include "stb_image_write.h"

#ifdef _WIN32
#define EXPORT extern "C" __declspec(dllexport)
#else
#define EXPORT extern "C"
#endif

EXPORT void sd_generic_free(void* ptr) {
  if (ptr) {
    free(ptr);
  }
}