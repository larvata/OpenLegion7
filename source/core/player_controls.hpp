#pragma once
#include "mission_step.hpp"
#include "crt_format.hpp"

namespace legion {
// 0x45f3a0 and the simulation services used by its input handlers.
void update_local_player(StepContext&);
void deploy_building(StepContext&);
void production_panel(StepContext&, int left, int top);
void building_controls(StepContext&);
void normal_controls(StepContext&, MissionStep::DragStack::Slot&);
std::uint16_t order_cursor(StepContext&);
bool has_indoor_weapons(const StepContext&);
CrtArg unit_name(const StepContext&, unsigned type, unsigned side);
std::int16_t order_building(StepContext& context, std::int16_t type, std::int16_t team, std::int16_t x, std::int16_t y);
void building_orders(StepContext& context, std::int16_t index, std::int16_t order, std::int16_t time, std::int16_t type,
                     std::int16_t flag);
std::span<const std::uint8_t> text_row(const GameText&, unsigned index);
std::string_view format_row(const GameText&, unsigned index);
CrtArg building_name(const GameText&, std::uint32_t type);
void play_sample(StepContext&, unsigned index, std::uint8_t level = 64, std::uint32_t frequency = 0xffffffff);
void post_status(MissionStart&, std::span<const std::uint8_t>, std::int16_t duration);
Unit& unit_row(ObjectWorld&, std::int32_t index, const char* where);
}
