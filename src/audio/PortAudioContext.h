#pragma once
// PortAudioContext.h — backward-compat alias for WASAPIContext.
#include "audio/WASAPIContext.h"

namespace sht {
using PortAudioContext = WASAPIContext;
} // namespace sht
