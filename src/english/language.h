#pragma once
#include "hanascript.h"
#include "hanaassets.h"
#include "hanarules.h"
namespace language {
inline uint8_t* rom=nullptr;
inline size_t size=0;
inline void prepare(uint8_t* image,size_t bytes) { rom=image; size=bytes;  }
inline void beforeFrame(uint32_t* r,size_t n) { hanaScript(r,n,rom,size,false); }
inline void beforeGraphics(uint32_t* r,unsigned n) { hanaAssets(r,n,rom,size); hanaRules(r,n,rom,size); hanaScript(r,n,rom,size); }
inline void afterGraphics(uint32_t*,unsigned) {}
}
