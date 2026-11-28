// =============================================================================
//  THE CASTLE - port PC
//  Tipi di base equivalenti a quelli di MSXgl (core.h).
//  Il core (cartella Core) e' C++ puro e non include header di Unreal.
// =============================================================================
#pragma once

#include <cstdint>
#include <cstddef>

namespace Castle
{
	typedef uint8_t  u8;
	typedef int8_t   i8;
	typedef uint16_t u16;
	typedef int16_t  i16;  // In SDCC "int" e' a 16 bit: dove il codice originale usa int si usa i16
	typedef uint32_t u32;
	typedef int32_t  i32;
	typedef char     c8;
}

#ifndef TRUE
#define TRUE  true
#endif
#ifndef FALSE
#define FALSE false
#endif

#define numberof(tab) (sizeof(tab) / sizeof((tab)[0]))
