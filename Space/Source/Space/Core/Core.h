#pragma once

// =======================Debug Break=======================
#ifdef SP_DEBUG
	#if defined(SP_PLATFORM_WINDOWS)
		#define SP_DEBUGBREAK() __debugbreak()
	#elif defined(SP_PLATFORM_LINUX)
		#include <signal.h>
		#define SP_DEBUGBREAK() raise(SIGTRAP)
	#else
		#error "Platform doesn't support debugbreak yet!"
	#endif
	#define SP_ENABLE_ASSERTS
#else
	#define SP_DEBUGBREAK()
#endif

#define SP_EXPAND_MACRO(x) x
#define SP_STRINGIFY_MACRO(x) #x

// =========================Storage=========================
#define BIT(x) 1 << (x)
#define KB(x) ((unsigned long long)1024 * x)
#define MB(x) ((unsigned long long)1024 * KB(x))
#define GB(x) ((unsigned long long)1024 * MB(x))

// =========================Macros==========================
#define SP_BIND_EVENT_FN(fn) std::bind(&fn, this, std::placeholders::_1)
