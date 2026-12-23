#pragma once
#include "mission_step.hpp"

namespace legion {
std::uint8_t terrain_byte(const StepContext&, std::int32_t cell, const char* site);
std::int16_t find_site(StepContext&, std::int16_t team, std::int16_t x, std::int16_t y,
                       std::int16_t width, std::int16_t height);
std::uint32_t find_good_dest(MissionStart&, const ObjectWorld&, std::int16_t unit, std::int16_t x, std::int16_t y);
int cell_direction(const GameTables&, const Unit&, int x, int y);
void face_cell(const GameTables&, Unit&, int x, int y, bool turn);
void retreat(StepContext&, std::int16_t id);
void move_ground(StepContext&, std::int16_t id);
void burst(StepContext&, int x, int y);
void detonation_report(StepContext&, std::int16_t team);
void place_crater(StepContext&, int x, int y, bool from_unit);
void update_shot(StepContext&, std::int16_t index, std::int16_t delta);
void draw_shot(StepContext&, std::int16_t index, DrawQueue&);
void fire_weapon(StepContext&, std::int16_t id, std::int16_t x, std::int16_t y);
void keep_vehicle_order(StepContext&, std::int16_t unit, std::int16_t order, std::int16_t a, std::int16_t b,
                        std::int16_t x, std::int16_t y);
void search_path(StepContext&, std::int16_t unit);
void release_unit_slot(MissionStart&, Unit&, const char* where);
// 0x424300, immediately or through command 13.
void set_unit_state(StepContext&, std::int16_t id, std::int16_t state);
// 0x452f30 (ore carrier) and 0x457740 (air transport).
void update_carrier(StepContext&, std::int16_t id);
// 0x454690, before the destination and order dispatch.
void ground_contact(StepContext&, std::int16_t id);
// 0x454d20, with the troop animation at 0x456e80 where applicable.
void update_ground_unit(StepContext&, std::int16_t id);
}
