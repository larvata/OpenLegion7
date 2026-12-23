#include "music_playback.hpp"
#include "panels.hpp"
#include "files.hpp"
#include <algorithm>
#include <fstream>
#include <stdexcept>
#include <string>

namespace legion {
namespace {
std::uint32_t music_track(const std::filesystem::path& app, unsigned index) {
    std::ifstream input(find_file(app, "legion.exe"), std::ios::binary);
    input.seekg(0xa8c28 + 4 * index); // 0x4aa228 in the target image
    std::array<unsigned char, 4> bytes{};
    if (!input.read(reinterpret_cast<char*>(bytes.data()), bytes.size()))
        throw std::runtime_error("Missing campaign music table at 0x4aa228");
    return bytes[0] | bytes[1] << 8 | bytes[2] << 16 | unsigned(bytes[3]) << 24;
}

std::string music_name(std::uint32_t track, std::int16_t terrain) {
    if (terrain == 3) track = 18;
    return "bgm" + std::to_string(track) + ".xm";
}
}

// 0x413637–0x4136db, player count one. The campaign path takes the
// signed remainder by 15, leaving the sixteenth entry unused.
std::string CampaignMusic::filename(const std::filesystem::path& app, const MissionMap& map) const {
    const auto index = (std::int32_t(map.mission_number) + std::int32_t(offset)) % 15;
    if (index < 0) throw std::runtime_error("Unported negative music index at 0x41364c");
    return music_name(music_track(app, index), map.terrain);
}

// 0x413675..0x4136da. The caller supplies the dword returned by
// 0x40c320, including 0xffffffff on timeout.
CampaignMusic::Selection CampaignMusic::multiplayer(const std::filesystem::path& app,
                                                     std::int16_t terrain,
                                                     std::uint32_t synchronized_value) {
    auto track = music_track(app, synchronized_value & 15);
    if (!track || track == 11 || track == 13 || track == 15 || track == 16) track = 1;
    return {track, music_name(track, terrain)};
}

// 0x41361a loads the module. 0x414c8b opens the device with playback
// still disabled, writes the two current levels and sets music speed zero.
MusicPlayback::MusicPlayback(const std::filesystem::path& app, const CampaignMusic& music,
                             const MissionMap& map) {
    load_mission_audio(app, music, map, nullptr, {});
}

// 0x413554..0x414cd6, single player. Before the device opens, the
// progress flips expose the module, the effect bank and the two clicks.
void MusicPlayback::load_mission_audio(const std::filesystem::path& app, const CampaignMusic& music,
                                       const MissionMap& map, MissionGraphics* graphics,
                                       LoadingProgress progress) {
    if (module || wave || mission_bank) throw std::runtime_error("Mission audio already loaded");
    options = audio_options(app);
    if (graphics) graphics->begin_audio(1, progress);
    if (options.use_sound == 1) module = load_xm(app, "sfx", music.filename(app, map));
    MissionSoundList standalone;
    if (graphics) graphics->prepare_effects(app, progress);
    else if (module) standalone.populate(app);
    if (!module) return;
    mission_bank.emplace(app, samples, graphics ? graphics->sound_list : standalone);
    if (graphics) {
        for (unsigned i = 0; i < mission_bank->slots.size(); ++i) {
            const auto handle = mission_bank->slots[i].handle;
            graphics->sample_handles[i] = samples.at(handle) ? handle : 0;
        }
    }
    progress();
    load_clicks(app);
    progress();
    open_wave(app, false);
    wave->tracker->ticks = wave->tick = ticks;
    wave->tracker->tick_left = wave->tick_left = tick_left;
    auto& ramps = levels();
    ramps = saved_levels;
    ramps[0].current = options.music; // 0x414cad, before the equal-level request
    ramps[1].current = options.sound;
    ramps[0].set(options.music, 0);
}

// 0x41cf32–0x41cfb6. Reopening resets the device position. The mixer
// clock continues, and 0x489696(1, 0) selects order 255 before row zero.
void MusicPlayback::start_mission(const std::filesystem::path& app) {
    if (!wave) return;
    auto levels = wave->tracker->volumes.ramps;
    levels[0].set(options.music, 0);
    close();
    open_wave(app, false);
    auto& tracker = *wave->tracker;
    tracker.ticks = wave->tick = ticks;
    tracker.tick_left = wave->tick_left = tick_left;
    tracker.volumes.ramps = levels;
    request_order(0);
    if (tracker.player.start(*module, tracker.voices))
        throw std::runtime_error("XM start failed at 0x489648");
}

MusicPlayback::MusicPlayback(const std::filesystem::path& app, std::string_view stem) {
    open_cinematic(app, stem, audio_options(app));
}

// 0x4510a8, 0x451246 and 0x451284 open a device with no module.
// Only the first one follows the stores at 0x450fae and 0x450fcf.
void MusicPlayback::open_front_device(const std::filesystem::path& app, const AudioOptions& config, bool first) {
    if (first) {
        saved_levels[0].current = config.music;
        saved_levels[1].current = config.sound;
    }
    open_transition(app, config);
    wave->volumes.ramps = saved_levels;
}

void MusicPlayback::open_cinematic(const std::filesystem::path& app, std::string_view stem,
                                   const AudioOptions& config) {
    options = config;
    auto name = std::string(stem) + ".xm";
    if (options.use_sound != 1 || !lookup_file(find_file(app, "anim"), name)) return;
    // At 0x450fcf the effects volume already has its configured
    // value. Resetting the module at 0x489747 only changes music.
    load_transition(app, name);
    open_transition(app, config);
    music_level().set(config.music, 0); // 0x40e6c4
    start_transition();
}

// 0x40e626 and 0x41d49f. Cinematics and the credits use different
// folders. Device setup precedes the music level change and start.
void MusicPlayback::load_transition(const std::filesystem::path& app, std::string_view file) {
    if (file.starts_with("SFX\\")) module = load_xm(app, "sfx", std::string(file.substr(4)));
    else module = load_xm(app, "anim", std::string(file));
}

void MusicPlayback::open_transition(const std::filesystem::path& app, const AudioOptions& config) {
    options = config;
    open_wave(app, false);
    wave->tick = ticks;
    wave->tick_left = tick_left;
    if (auto& tracker = wave->tracker) {
        tracker->ticks = ticks;
        tracker->tick_left = tick_left;
        // 0x489747 leaves the loaded module at 128. The later call to
        // 0x489d51 sets the target only when the current level differs.
        tracker->volumes.ramps = saved_levels;
        tracker->volumes.ramps[0].current = 128;
        tracker->volumes.ramps[1].current = options.sound;
    }
}

void MusicPlayback::start_transition() {
    auto& tracker = *wave.value().tracker;
    // Direct current-byte stores at 0x40e6d2 and 0x41d4d9 after
    // 0x489d51, even when it refused or ignored the request.
    tracker.volumes.ramps[0].current = options.music;
    if (tracker.player.start(module.value(), tracker.voices))
        throw std::runtime_error("XM start failed at 0x489648");
}

// 0x4512d6–0x45136c loads the title module without starting it.
MusicPlayback::MusicPlayback(const std::filesystem::path& app, Screen screen) {
    if (screen == Screen::menu) open_menu(app);
    else open_title(app);
}

void MusicPlayback::open_title(const std::filesystem::path& app) {
    options = audio_options(app);
    if (options.use_sound != 1) return;
    module = load_xm(app, "sfx", "title.xm");
    open_wave(app, false);
    wave->tracker->ticks = wave->tick = ticks;
    wave->tracker->tick_left = wave->tick_left = tick_left;
    auto& ramps = levels();
    ramps = saved_levels;
    ramps[0].current = options.music; // 0x451355
    ramps[1].current = options.sound;
}

// 0x451418–0x4514a6. Both sample loads precede opening the device.
// The player starts after the two configured volume bytes are written.
void MusicPlayback::open_menu(const std::filesystem::path& app) {
    options = audio_options(app);
    if (options.use_sound != 1) return;
    module = load_xm(app, "sfx", "stats.xm");
    load_clicks(app);
    open_wave(app, true);
    wave->tracker->ticks = wave->tick = ticks;
    wave->tracker->tick_left = wave->tick_left = tick_left;
    auto& ramps = levels();
    ramps = saved_levels;
    ramps[0].current = 128; // 0x489747, followed by the setter at 0x45147c
    ramps[0].set(options.music, 0);
    ramps[0].current = options.music;
    ramps[1].current = options.sound;
}

void MusicPlayback::load_clicks(const std::filesystem::path& app) {
    click_slot = samples.load(app, "opclick.wav");
    centered_slot = samples.load(app, "opclick.wav");
    if (!samples.at(centered_slot)) click_slot = 0; // 0x414c01
}

void MusicPlayback::play_handle(unsigned handle, unsigned channel, std::uint8_t level,
                                std::uint32_t frequency, std::uint8_t pan) {
    if (!wave || !handle) return;
    const auto& sample = samples.at(handle);
    if (sample) wave->effects.play(*sample, wave->tick, std::uint8_t(channel), level, frequency, pan);
}

void MusicPlayback::positional_effect(unsigned index, std::int16_t camera_x, std::int16_t camera_y,
                                      std::int16_t x, std::int16_t y) {
    if (wave && mission_bank)
        mission_bank->play(wave->effects, samples, wave->tick, index, camera_x, camera_y, x, y);
}

void MusicPlayback::positional_effect_on(unsigned index, unsigned channel, std::int16_t camera_x,
                                         std::int16_t camera_y, std::int16_t x, std::int16_t y) {
    if (wave && mission_bank)
        mission_bank->play(wave->effects, samples, wave->tick, index, camera_x, camera_y, x, y,
                           channel - mission_bank->slots.at(index).channel);
}

// 0x416f90 records even rejected requests.
void MusicPlayback::request_order(int order) {
    requested_order = order;
    if (wave) {
        wave->tracker->select_order(order);
        wave->tracker->volumes.ramps[0].set(options.music, 0);
    }
}

void MusicPlayback::countdown_sound(int index, std::int16_t camera_x, std::int16_t camera_y,
                                    std::int16_t x, std::int16_t y) {
    // 0x45b690–0x45b6f2. Even inaudible calls record the object index.
    constexpr unsigned slot = 33;
    const auto channel = MissionEffects::channel(slot);
    for (unsigned i = 0; i < 2; ++i) {
        if (wave && mission_bank)
            mission_bank->play(wave->effects, samples, wave->tick, slot, camera_x, camera_y,
                               x, y, i);
    }
    channel_sources.at(channel) = channel_sources.at(channel + 1) = index;
}

void MusicPlayback::menu_click() {
    if (wave && samples.at(click_slot)) wave->effects.menu_click(*samples.at(click_slot), wave->tick);
}

// 0x40dbbd and 0x40dbfb use the second handle. 0x46f768 forces pan 32.
void MusicPlayback::centered_click() {
    if (wave && samples.at(centered_slot)) wave->effects.play(*samples.at(centered_slot), wave->tick, 0, 64, 22000, 32);
}

// 0x40e05b and 0x40e07a write only the current byte of each ramp.
void MusicPlayback::set_volume(unsigned channel, std::uint8_t level) {
    if (wave) wave->tracker->volumes.ramps.at(channel).current = level;
    (channel ? options.sound : options.music) = level;
}

void MusicPlayback::reopen(const std::filesystem::path& app, const AudioOptions& settings) {
    if (!wave) return;
    options = settings;
    played = 0;
    wave->reopen(app, options);
}

// 0x40e7d3, 0x40e7e8 and 0x46fbcc–0x46fc12.
void MusicPlayback::fade() {
    wave->tracker->volumes.ramps[0].set(0, 1);
}

void MusicPlayback::stop() {
    if (wave->tracker) wave->tracker->player.stop(*module, wave->tracker->voices);
}

// 0x489623 only clears the device flag. Both the reset at 0x48972a
// and the stop at 0x4897ec start after the reserved effect channels.
void MusicPlayback::open_wave(const std::filesystem::path& app, bool start) {
    wave.emplace(app, options, module ? &*module : nullptr, start);
    if (saved_effects) {
        wave->effects.voices = *saved_effects;
        saved_effects.reset();
    }
}

void MusicPlayback::close() {
    // 0x486eda closes waveOut without clearing 0x54932c or 0x549324.
    ticks = wave->tick;
    tick_left = wave->tick_left;
    saved_levels = levels();
    saved_effects = wave->effects.voices;
    played = 0;
    wave.reset();
}

void MusicPlayback::unload() {
    // 0x46fbfa frees the bank, leaving the slot values intact. The
    // reference heap retains the bytes of a still playing sample.
    // Never keep a span into a bank that is about to be released.
    if (saved_effects) {
        for (std::size_t i = 0; i < saved_effects->size(); ++i) {
            auto& voice = (*saved_effects)[i];
            auto& bytes = retained_samples[i];
            if (!voice.channel.mask1) {
                voice.samples = {};
                bytes.clear();
            } else if (voice.samples.data() != bytes.data()) {
                bytes.assign(voice.samples.begin(), voice.samples.end());
                voice.samples = bytes;
            }
        }
    }
    module.reset();
    mission_bank.reset();
    samples = {};
    click_slot = centered_slot = 0;
}

void MusicPlayback::timer() {
    wave->update(played * wave->stride);
}

std::vector<std::uint8_t> MusicPlayback::render(unsigned frames) {
    std::vector<std::uint8_t> pcm;
    std::size_t remaining = std::size_t(frames) * wave->stride;
    pcm.reserve(remaining);
    std::size_t offset = (played * wave->stride) % wave->ring.size();
    while (remaining) {
        const auto count = std::min(remaining, wave->ring.size() - offset);
        auto start = wave->ring.begin() + offset;
        pcm.insert(pcm.end(), start, start + count);
        remaining -= count;
        offset = 0;
    }
    played += frames;
    return pcm;
}
}
