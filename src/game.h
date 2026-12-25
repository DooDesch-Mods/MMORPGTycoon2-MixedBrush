// Layout and functions of MT2.exe, Steam build 26719430, and small helpers around them.
#pragma once
#include <cstddef>
#include <cstdint>

namespace mixedbrush::game {
inline uintptr_t image = 0;

// Functions that this mod replaces in the tables of the game
constexpr uintptr_t tile_pressed = 0x74f4e0, tool_tick = 0x5dad70, tool_hover = 0x5dc0b0, add_paint = 0x5db7c0, add_paint_entry = 0x5dc090;
// Functions that it calls
constexpr uintptr_t highlight = 0x74c400, read_selection = 0x5d5b50, make_preview = 0x5d6050, release_preview = 0x9ad150, show_preview = 0x9ad1a0, place_preview = 0x9ad3b0;
constexpr uintptr_t release = 0x1270520, allocate_array = 0xa0d280, release_array = 0xa0be40;
constexpr uintptr_t price_of = 0x44c0c0, bank = 0xb2e310, can_pay = 0x55200;
constexpr uintptr_t scenery_models = 0xb3cf20, category_name = 0x44d670, model_of = 0x2d2210, find_model = 0x30e2d0;
// Functions that use the same fields
constexpr uintptr_t change_selection = 0x5d5990, set_brush_size = 0x5d5880, update_previews = 0x5d9c70, select_tile = 0x748c00;

// Tables and global values
constexpr uintptr_t tile_class = 0x170de60, scenery_tool_class = 0x173fa50, painter_class = 0x173fc58, transform_array = 0x174c7a0;
constexpr uintptr_t pressed_slot = tile_class + 38 * 8, hover_slot = scenery_tool_class + 38 * 8, tick_slot = scenery_tool_class + 44 * 8, paint_slot = painter_class;
constexpr uintptr_t cursor = 0x13eb9d0, economy = 0x13eb220;

constexpr size_t cursor_tool = 0x190;
enum Tile : size_t { tile_list = 0x350, tile_selected = 0x448, tile_picks = 0x456 };
enum List : size_t { list_tiles = 0x348, list_count = 0x350, list_selected = 0x358 };
constexpr size_t window_list = 0x4e8;
enum Tool : size_t {
    tool_painter = 0x150, tool_mode = 0x174, tool_category = 0x178, tool_variant = 0x17c, tool_index = 0x368, tool_previews = 0x378, tool_preview_count = 0x380,
    tool_radius = 0x388, tool_window = 0x408, tool_kinds = 0x418, tool_kind_count = 0x420, tool_placed = 0x6c1, tool_options = 0xb68, tool_pattern = 0xbc0,
};
enum Mode : int { single = 0, erase = 1, brush = 2 };
constexpr size_t option_scale = 0x44;
constexpr size_t pattern_x = 8, pattern_z = 0x10, pattern_dots = 2;
constexpr size_t bounds_min = 0x64, bounds_max = 0x70;

struct Kind {
    int32_t category, variant;
};
// Place, turn and size of a dot. The first four values are the turn.
struct Transform {
    float turn[4], x, y, z;
    unsigned char rest[0x50];
};
static_assert(sizeof(Transform) == 0x6c);
struct Transforms {
    uintptr_t vtable;
    Transform* data;
    int32_t count, capacity;
};
struct Preview {
    float matrix[16], color[4];
    void* group;
    unsigned char rest[0x20];
};
static_assert(sizeof(Preview) == 0x78 && offsetof(Preview, group) == 0x50);

template <class T> T& at(void* object, size_t offset) { return *reinterpret_cast<T*>(static_cast<char*>(object) + offset); }
template <class R, class... A> R call(uintptr_t rva, A... arguments) { return reinterpret_cast<R (*)(A...)>(image + rva)(arguments...); }
template <class T> T& global(uintptr_t rva) { return *reinterpret_cast<T*>(image + rva); }
inline bool is(void* object, uintptr_t vtable) { return at<uintptr_t>(object, 0) == image + vtable; }
}
