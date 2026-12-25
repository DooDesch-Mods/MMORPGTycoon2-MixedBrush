// Length and SHA-256 of the functions of MT2.exe, Steam build 26719430, that this mod calls, replaces or relies on.
#pragma once
#include "game.h"

namespace mixedbrush::game {
struct Pin {
    uintptr_t rva;
    size_t length;
    const char* sha256;
};
constexpr Pin pins[] = {
    {tile_pressed, 508, "037791a6757768dccb9bd74d2afa569f0f48eabab261bd7bc1eda63cd2d90625"},
    {tool_tick, 2626, "0f45a6a49ac647f917cd83cca0214ef5572bafc204ec951d46d672134d2aa0ce"},
    {tool_hover, 1115, "1351b761c026f34377221c19a4794c1f6fe302bf0c8dc4f7173cfad9331e3759"},
    {add_paint, 2255, "df29e1b866b965c1dacd570c8cb1eb2f57d9fc077d91126d540b5774f17bb518"},
    {add_paint_entry, 12, "ee2e6276dbb136e3d52cef0ffdbc0bbb60eed50933ef2422dd222a9f962fd311"},
    {highlight, 63, "f4ac061619bd21ec22663ccac9e49ba7ada4c9f3f4f57f260955fe9b0a665360"},
    {make_preview, 551, "8ab1d4981e081dc6efc398a4376dc02bdd96795e026e6c379936a09fbbc8778b"},
    {read_selection, 54, "536ddd75a62af60a7f1e62d808f12d3c023a5cea71238628f1022206dded3121"},
    {change_selection, 433, "8d8216adc3dab73643297f8c59d8a7ef3dff11b82e0c600b9cb62616cb6979bb"},
    {set_brush_size, 202, "02571e499e8255d147baa3c551fef000da9a582cf2b78baf0b17eeb17cc45ded"},
    {update_previews, 3021, "aaa110e96ffccea8383a00114e552607ee22af27b83ad665ec8bfff867143d4c"},
    {release_preview, 27, "6c10f193d5f192ecbcdea227c44ca0b4cf1d9d4066de99ad93baac785792c9a9"},
    {show_preview, 33, "ec67ec222f5dbb52cbc732ffad07b179c0f74188c00c04ece4ab66c243527786"},
    {place_preview, 331, "467a6016ee9f5ab288e2f34122907e2b6b4fbf6dd1395333133c0e697ed75583"},
    {release, 5, "e9ab90c444349e5519ccd2b45abfa34798b6965f642cb676d8261ec3a872d6fc"},
    {allocate_array, 70, "cab681b69b2af0e02cb2c8b1a07d6f9d261568c15144a39e3bc416a12d9fc188"},
    {release_array, 5, "24553a6120242bf5304f3fb68e3abb407a2d1a7bc67a7c911f89c93d36b447bf"},
    {price_of, 66, "c3e2105ec7db73b2f8b1c8013f76cb72bbd465b5ec0d584a567fb33d2f5be043"},
    {bank, 461, "93ec029abf4dab8621bbd775963123c8591daaf6bfb7bedaadb76b33bc289291"},
    {can_pay, 25, "1cee34d4587ddb599644875e94e3df26232a0aea07c38f28b626cafeffd6c7e2"},
    {scenery_models, 277, "15e59e0bb66852a702a60bdf77367bf6f1172ea7f1363ea68b5c74d440a78701"},
    {category_name, 89, "8731ea94b5a2550dfdb6df7d4df0c7a1026aac091ec51314c2e6ba8dfbfbe7f7"},
    {model_of, 8, "3fb40499bc09851168225f48214fced13d05bfaf4e79a475979b0d5e535e6bfd"},
    {find_model, 462, "87259bbe276456311f325e0766cb3e32b2c8aa86e5e69176e84965c4da3873c3"},
    {select_tile, 162, "62f85b27276a7a3d8332343d2581d27086f10c0651928ca1bfb6b48f9d92654a"},
};
}
