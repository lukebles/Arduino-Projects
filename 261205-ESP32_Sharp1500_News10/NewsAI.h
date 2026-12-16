#pragma once
#include "NewsBasic.h"
namespace NewsAI {
void begin();
void annotate(NewsBasic::News& news);
unsigned cacheSize();
}
