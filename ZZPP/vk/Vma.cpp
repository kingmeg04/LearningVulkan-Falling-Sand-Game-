// Must not include VkCommon.h, Context.h or anything that already pulled in VMA first.

#if defined(__GNUC__)
  #pragma GCC diagnostic push
  #pragma GCC diagnostic ignored "-Wunused-variable"
  #pragma GCC diagnostic ignored "-Wunused-parameter"
  #pragma GCC diagnostic ignored "-Wmissing-field-initializers"
  #pragma GCC diagnostic ignored "-Wparentheses"
#endif

#define VMA_IMPLEMENTATION
#include <vma/vk_mem_alloc.h>      // same path as VkCommon.h

#if defined(__GNUC__)
  #pragma GCC diagnostic pop
#endif