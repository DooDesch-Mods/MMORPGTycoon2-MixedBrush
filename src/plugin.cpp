// Several kinds of scenery for one brush: Ctrl + click adds kinds in the scenery window, and every dot of the brush
// gets one of them at random.
#include "mt2fw/plugin.h"
#include "game.h"
#include "mix.h"
#include "pins.h"
#include <windows.h>
#include <bcrypt.h>
#include <algorithm>
#include <cstring>
#include <iterator>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>
#include <nlohmann/json.hpp>

namespace mixedbrush {
namespace {
using Json = nlohmann::json;
using game::at;
using game::call;
constexpr const char* mod_id = "doodesch.mixedbrush";
constexpr uint64_t check_interval = 500, retry_interval = 5000;

const MT2FW_Host* host = nullptr;
uint64_t tokens[3]{};
bool prepared = false, hooked = false, world_open = false;
uint64_t next_check = 0;
std::string last_failure;
std::mt19937 rng{std::random_device{}()};

// The game calls the replaced functions in its own update on the main thread, where the framework runs its events too.
struct {
    void* tool = nullptr;
    std::vector<int> kinds;
    Dots dots;
    std::unordered_map<void*, int> groups;  // the game keeps one group of models per kind
    bool mixed = false;                     // some previews can show another kind than the game expects
    bool fresh = false;                     // every dot gets a new kind
    float radius = 0;
} state;
// Written to the log by the next update
struct {
    int objects = 0;
    size_t kinds = 0;
    bool selection = false;
} report;

Json request(const char* operation, const Json& arguments) {
    static std::vector<char> output(4 * 1024 * 1024);
    const auto encoded = arguments.dump();
    const auto length = host->request(host->context, operation, encoded.c_str(), output.data(), output.size());
    if (!length || length > output.size()) throw std::runtime_error(std::string("No framework response for ") + operation);
    const auto response = Json::parse(output.data(), output.data() + length - 1);
    if (!response.value("ok", false)) throw std::runtime_error(std::string(operation) + ": " + response.value("error", std::string("failed")));
    return response.at("result");
}
void log(const char* level, const std::string& message) {
    try {
        request("log", {{"level", level}, {"message", message}});
    } catch (const std::exception& error) {
        OutputDebugStringA(("error: Mixed Brush: " + message + "; log failed: " + error.what() + "\n").c_str());
    }
}
// A cause that repeats every update is written once.
void failure(const std::string& cause) {
    if (cause == last_failure) return;
    last_failure = cause;
    log("error", cause);
}

// ---- The scenery window

bool ctrl_held() {
    static const auto modifiers = [] {
        const auto sdl = GetModuleHandleW(L"SDL3.dll");
        return sdl ? reinterpret_cast<uint16_t (*)()>(GetProcAddress(sdl, "SDL_GetModState")) : nullptr;
    }();
    constexpr uint16_t left_or_right_ctrl = 0x00c0;
    return modifiers ? (modifiers() & left_or_right_ctrl) != 0 : GetAsyncKeyState(VK_CONTROL) < 0;
}
void* list_of(void* tool) {
    void* const window = at<void*>(tool, game::tool_window);
    return window ? at<void*>(window, game::window_list) : nullptr;
}
// The scenery tool in the hand of the player if this list belongs to it.
void* tool_of(void* list) {
    void* const cursor = game::global<void*>(game::cursor);
    void* const tool = cursor ? at<void*>(cursor, game::cursor_tool) : nullptr;
    return tool && list && game::is(tool, game::scenery_tool_class) && list_of(tool) == list ? tool : nullptr;
}
// The highlighted tiles are the selection, so the player always paints what the window shows.
std::vector<int> selection(void* tool) {
    std::vector<int> kinds;
    void* const list = list_of(tool);
    if (!list || !at<void*>(list, game::list_selected)) return kinds;
    void** const tiles = at<void**>(list, game::list_tiles);
    const int count = std::min(at<int32_t>(list, game::list_count), at<int32_t>(tool, game::tool_kind_count));
    for (int i = 0; i < count; ++i)
        if (at<uint8_t>(tiles[i], game::tile_selected)) kinds.push_back(i);
    return kinds;
}
const game::Kind& kind_at(void* tool, int index) { return at<game::Kind*>(tool, game::tool_kinds)[index]; }

// The tile whose kind the game itself uses. The highlights stay as they are.
void select(void* list, int index) { at<void*>(list, game::list_selected) = at<void**>(list, game::list_tiles)[index]; }

using Pressed = void (*)(void*, void*, void*);
void on_tile_pressed(void* tile, void* button, void* point) {
    const auto games = reinterpret_cast<Pressed>(game::image + game::tile_pressed);
    void* const list = at<void*>(tile, game::tile_list);
    void* const tool = ctrl_held() && at<uint8_t>(tile, game::tile_picks) ? tool_of(list) : nullptr;
    if (!tool || !at<void*>(list, game::list_selected)) return games(tile, button, point);
    const bool was_selected = at<uint8_t>(tile, game::tile_selected) != 0;
    // Sound and movement of the tile as usual, but the other tiles stay selected.
    at<uint8_t>(tile, game::tile_picks) = 0;
    games(tile, button, point);
    at<uint8_t>(tile, game::tile_picks) = 1;
    if (!was_selected) {
        call<void>(game::highlight, tile, true);
    } else {
        void** const tiles = at<void**>(list, game::list_tiles);
        auto left = selection(tool);
        std::erase_if(left, [&](int i) { return tiles[i] == tile; });
        if (left.empty()) return;  // as in the game, one kind always stays selected
        call<void>(game::highlight, tile, false);
        if (at<void*>(list, game::list_selected) == tile) {
            select(list, left.front());
            // The game sets the scale back when its selection changes.
            void* const options = at<void*>(tool, game::tool_options);
            const float scale = at<float>(options, game::option_scale);
            call<void>(game::read_selection, tool);
            at<float>(options, game::option_scale) = scale;
        }
    }
    report.selection = true;
}

// ---- The preview under the pointer

// Half the width of a kind, as the game measures it for the distance between the dots.
float radius_of(void* tool, int index) {
    const auto& kind = kind_at(tool, index);
    void* const model = call<void*>(game::model_of, call<void*>(game::scenery_models), call<void*>(game::category_name, kind.category), kind.variant);
    if (!model) return 0;
    const float* const low = &at<float>(model, game::bounds_min);
    const float* const high = &at<float>(model, game::bounds_max);
    return std::max(high[0] - low[0], high[2] - low[2]) / 2;
}
float mean_radius(void* tool, const std::vector<int>& kinds) {
    float sum = 0;
    int count = 0;
    for (const int kind : kinds)
        if (const float radius = radius_of(tool, kind); radius > 0) sum += radius, ++count;
    return count ? sum / float(count) : 0;
}
void forget() {
    state.tool = nullptr;
    state.kinds.clear();
    state.dots.clear();
    state.groups.clear();
    state.mixed = state.fresh = false;
    state.radius = 0;
}
bool is_brush(void* tool) { return at<int32_t>(tool, game::tool_mode) == game::brush; }
void before_previews(void* tool) {
    auto kinds = selection(tool);
    // An empty selection also means that the window got another list.
    if (tool != state.tool || kinds.empty()) {
        forget();
        state.tool = tool;
    }
    if (kinds != state.kinds) {
        state.kinds = std::move(kinds);
        state.fresh = true;
        state.radius = state.kinds.size() > 1 || state.mixed ? mean_radius(tool, state.kinds) : 0;
    }
    if (is_brush(tool) && state.radius > 0) at<float>(tool, game::tool_radius) = state.radius;
}
game::Preview* make_preview(void* tool, int kind) {
    auto& index = at<int32_t>(tool, game::tool_index);
    const int games = std::exchange(index, kind);
    auto* const made = call<game::Preview*>(game::make_preview, tool);
    index = games;
    if (made) state.groups[made->group] = kind;
    return made;
}
// Gives every preview the kind of its dot. The game makes all of them with one kind.
void after_previews(void* tool) {
    if (!is_brush(tool) || state.kinds.empty() || (state.kinds.size() < 2 && !state.mixed) || state.kinds != selection(tool)) return;
    void* const pattern = at<void*>(tool, game::tool_pattern);
    auto** const previews = at<game::Preview**>(tool, game::tool_previews);
    const int count = at<int32_t>(tool, game::tool_preview_count);
    if (!pattern || count <= 0) return;
    const float middle_x = at<float>(pattern, game::pattern_x), middle_z = at<float>(pattern, game::pattern_z);
    static std::vector<Dot> dots;
    dots.clear();
    for (int i = 0; i < count; ++i) {
        auto*& preview = previews[i];
        if (!preview) {
            dots.push_back({0, 0, -1});
            continue;
        }
        const auto known = state.groups.find(preview->group);
        const int shown = known == state.groups.end() ? -1 : known->second;
        const float x = preview->matrix[12] - middle_x, z = preview->matrix[14] - middle_z;
        int kind = state.fresh ? -1 : state.dots.find(size_t(i), x, z);
        // While the brush turns or changes its density, the models stay and only move.
        if (kind < 0 && !state.fresh && size_t(i) < state.dots.size() && contains(state.kinds, shown)) kind = shown;
        if (kind < 0) kind = roll(state.kinds, rng);
        if (kind != shown) {
            if (auto* const made = make_preview(tool, kind)) {
                call<void>(game::show_preview, made, true);
                call<void>(game::place_preview, made, preview->matrix, preview->color);
                call<void>(game::release_preview, preview);
                call<void>(game::release, preview, sizeof *preview);
                preview = made;
            }
        }
        dots.push_back({x, z, kind});
    }
    state.dots.set(dots);
    state.fresh = false;
    state.mixed = state.kinds.size() > 1;
    if (!state.mixed) state.radius = 0;
}

using Hover = void (*)(void*, void*, void*);
void on_hover(void* tool, void* first, void* point) {
    before_previews(tool);
    reinterpret_cast<Hover>(game::image + game::tool_hover)(tool, first, point);
    after_previews(tool);
}
using Tick = void (*)(void*, float);
void on_tick(void* tool, float seconds) {
    before_previews(tool);
    const bool placing = at<int32_t>(tool, game::tool_mode) == game::single && at<uint8_t>(tool, game::tool_placed);
    reinterpret_cast<Tick>(game::image + game::tool_tick)(tool, seconds);
    // One object at a time: the next one is a new kind of the selection. The game shows it with the next movement.
    if (placing && !at<uint8_t>(tool, game::tool_placed) && state.kinds.size() > 1 && state.kinds == selection(tool)) select(list_of(tool), roll(state.kinds, rng));
    after_previews(tool);
}

// ---- The brush

// Stands in for the pattern of the brush and hands out the dots of one kind.
struct Share {
    const void* const* methods;
    const std::vector<game::Transform>* dots;
};
void share_dots(Share* share, game::Transforms* out, const void*) {
    auto* const data = call<game::Transform*>(game::allocate_array, share->dots->size() * sizeof(game::Transform));
    std::memcpy(data, share->dots->data(), share->dots->size() * sizeof(game::Transform));
    if (out->data) call<void>(game::release_array, out->data);
    out->data = data;
    out->count = out->capacity = int32_t(share->dots->size());
}
void share_unused(Share*) {}
const void* const share_methods[] = {reinterpret_cast<const void*>(&share_unused), reinterpret_cast<const void*>(&share_unused), reinterpret_cast<const void*>(&share_dots)};

using Paint = void (*)(void*, const void*);
void on_paint(void* painter, const void* shape) {
    const auto games = reinterpret_cast<Paint>(game::image + game::add_paint_entry);
    void* const tool = static_cast<char*>(painter) - game::tool_painter;
    auto& pattern = at<void*>(tool, game::tool_pattern);
    const auto kinds = is_brush(tool) && pattern ? selection(tool) : std::vector<int>{};
    if (kinds.size() < 2) return games(painter, shape);

    game::Transforms all{game::image + game::transform_array, nullptr, 0, 0};
    reinterpret_cast<void (*)(void*, game::Transforms*, const void*)>(at<void**>(pattern, 0)[game::pattern_dots])(pattern, &all, shape);
    const float middle_x = at<float>(pattern, game::pattern_x), middle_z = at<float>(pattern, game::pattern_z);
    std::vector<std::vector<game::Transform>> shares(kinds.size());
    const bool previewed = tool == state.tool && !state.fresh && state.kinds == kinds;
    int price = 0;
    for (int i = 0; i < all.count; ++i) {
        const auto& dot = all.data[i];
        int kind = previewed ? state.dots.find(size_t(i), dot.x - middle_x, dot.z - middle_z) : -1;
        if (!contains(kinds, kind)) kind = roll(kinds, rng);
        shares[size_t(std::find(kinds.begin(), kinds.end(), kind) - kinds.begin())].push_back(dot);
        price += call<int>(game::price_of, kind_at(tool, kind).category);
    }
    const int count = all.count;
    if (all.data) call<void>(game::release_array, all.data);
    if (!count) return games(painter, shape);
    // Like the game: too little money for all dots means that nothing happens.
    if (game::global<void*>(game::economy) && !call<bool>(game::can_pay, call<void*>(game::bank), price)) return;

    // One call per kind. The game keeps what the same stroke has planted, so the calls do not clear each other's objects.
    auto& category = at<int32_t>(tool, game::tool_category);
    auto& variant = at<int32_t>(tool, game::tool_variant);
    const auto games_pattern = pattern;
    const int games_category = category, games_variant = variant;
    for (size_t i = 0; i < kinds.size(); ++i) {
        if (shares[i].empty()) continue;
        Share share{share_methods, &shares[i]};
        category = kind_at(tool, kinds[i]).category;
        variant = kind_at(tool, kinds[i]).variant;
        pattern = &share;
        games(painter, shape);
        pattern = games_pattern;
    }
    category = games_category;
    variant = games_variant;
    state.fresh = true;  // the next stamp does not repeat this one
    report.objects += count;
    report.kinds = kinds.size();
}

// ---- Tables of the game

std::string sha256(const void* data, size_t length) {
    unsigned char hash[32]{};
    const auto status = BCryptHash(BCRYPT_SHA256_ALG_HANDLE, nullptr, 0, static_cast<PUCHAR>(const_cast<void*>(data)), ULONG(length), hash, sizeof hash);
    if (status < 0) throw std::runtime_error("SHA-256 failed: " + std::to_string(status));
    std::string text;
    for (const auto byte : hash) {
        text += "0123456789abcdef"[byte >> 4];
        text += "0123456789abcdef"[byte & 15];
    }
    return text;
}
void prepare() {
    game::image = reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr));
    for (const auto& pin : game::pins)
        if (sha256(reinterpret_cast<const void*>(game::image + pin.rva), pin.length) != pin.sha256)
            throw std::runtime_error("This MT2.exe build is not supported, or another mod changed the scenery tools. The brush stays as it is in the game");
    prepared = true;
}
struct Slot {
    uintptr_t place, games;
    void* own;
};
const Slot slots[] = {
    {game::pressed_slot, game::tile_pressed, reinterpret_cast<void*>(&on_tile_pressed)},
    {game::hover_slot, game::tool_hover, reinterpret_cast<void*>(&on_hover)},
    {game::tick_slot, game::tool_tick, reinterpret_cast<void*>(&on_tick)},
    {game::paint_slot, game::add_paint_entry, reinterpret_cast<void*>(&on_paint)},
};
// Puts a function into a table of the game if the expected one is there.
void swap(const Slot& slot, bool on) {
    auto* const place = reinterpret_cast<void**>(game::image + slot.place);
    void* const games = reinterpret_cast<void*>(game::image + slot.games);
    if (*place != (on ? games : slot.own)) throw std::runtime_error("Another mod changed the scenery tools of the game");
    DWORD old = 0;
    if (!VirtualProtect(place, sizeof *place, PAGE_READWRITE, &old)) throw std::runtime_error("The scenery tools of the game are write protected: " + std::to_string(GetLastError()));
    InterlockedExchangePointer(place, on ? slot.own : games);
    if (!VirtualProtect(place, sizeof *place, old, &old)) log("warn", "A table of the game stays writable: " + std::to_string(GetLastError()));
}
void uninstall() {
    if (!hooked) return;
    for (const auto& slot : slots) {
        try {
            swap(slot, false);
        } catch (const std::exception& error) {
            failure(error.what());
        }
    }
    hooked = false;
    forget();
    log("info", "The mixed brush is off");
}
void install() {
    if (!prepared) prepare();
    size_t done = 0;
    try {
        for (; done < std::size(slots); ++done) swap(slots[done], true);
    } catch (...) {
        while (done--) swap(slots[done], false);
        throw;
    }
    hooked = true;
    log("info", "The mixed brush is ready");
}

// ---- Events of the framework

bool singleplayer() { return request("patches.status", Json::object()).at("authority").at("api.time.set").at("allowed").get<bool>(); }
void write_report() {
    if (std::exchange(report.selection, false)) log("debug", "Kinds in the selection: " + std::to_string(state.kinds.size()));
    if (const int objects = std::exchange(report.objects, 0)) log("debug", "Painted " + std::to_string(objects) + " dots with " + std::to_string(report.kinds) + " kinds");
}
void MT2FW_CALL on_update(void*, const char*, size_t) {
    const auto now = GetTickCount64();
    if (!world_open || now < next_check) return;
    next_check = now + check_interval;
    try {
        if (!singleplayer()) return uninstall();
        if (!hooked) install();
        write_report();
        last_failure.clear();
    } catch (const std::exception& error) {
        next_check = now + retry_interval;
        failure(error.what());
    }
}
void MT2FW_CALL on_world_ready(void*, const char*, size_t) {
    world_open = true;
    next_check = 0;
}
void MT2FW_CALL on_world_leave(void*, const char*, size_t) {
    world_open = false;
    uninstall();
}
void unsubscribe() {
    for (auto& token : tokens)
        if (token) host->unsubscribe(host->context, std::exchange(token, 0));
}
}
}

extern "C" MT2FW_EXPORT int MT2FW_CALL MT2FW_PluginQuery(MT2FW_PluginInfo* info) {
    if (!info || info->size < sizeof *info || info->abi_version != MT2FW_ABI_VERSION) return 0;
    info->id = mixedbrush::mod_id;
    info->version = MIXEDBRUSH_VERSION;
    return 1;
}
extern "C" MT2FW_EXPORT int MT2FW_CALL MT2FW_PluginLoad(const MT2FW_Host* api) {
    using namespace mixedbrush;
    if (!api || api->size < sizeof *api || api->abi_version != MT2FW_ABI_VERSION) return 0;
    host = api;
    try {
        tokens[0] = host->subscribe(host->context, "update", on_update, nullptr);
        tokens[1] = host->subscribe(host->context, "world_ready", on_world_ready, nullptr);
        tokens[2] = host->subscribe(host->context, "world_leave", on_world_leave, nullptr);
        if (std::any_of(std::begin(tokens), std::end(tokens), [](uint64_t token) { return !token; })) throw std::runtime_error("Event subscription failed");
        return 1;
    } catch (const std::exception& error) {
        failure(std::string("Load: ") + error.what());
        unsubscribe();
        host = nullptr;
        return 0;
    }
}
extern "C" MT2FW_EXPORT void MT2FW_CALL MT2FW_PluginShutdown() {
    using namespace mixedbrush;
    if (!host) return;
    unsubscribe();
    uninstall();
    host = nullptr;
}
