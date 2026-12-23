#pragma once

namespace legion { class MissionRuntime; }

namespace legion_sdl {
class Screen;
struct Closed {};

// Dispatch at most one event, like the individual PeekMessageA callers.
// With a screen, mouse positions are mapped from the window to 640x480.
bool poll_event(legion::MissionRuntime&, const Screen* = nullptr);
}
