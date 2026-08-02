#pragma once

#if defined(_WIN32) || defined(__CYGWIN__)
#if defined(MAKOTO_ENGINE_BUILD_SHARED)
#define MAKOTO_API __declspec(dllexport)
#elif defined(MAKOTO_ENGINE_USE_SHARED)
#define MAKOTO_API __declspec(dllimport)
#else
#define MAKOTO_API
#endif
#define MAKOTO_CALL __cdecl
#else
#if defined(MAKOTO_ENGINE_BUILD_SHARED)
#define MAKOTO_API __attribute__((visibility("default")))
#else
#define MAKOTO_API
#endif
#define MAKOTO_CALL
#endif

