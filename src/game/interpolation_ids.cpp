// Matrix IDs for RT64's frame interpolation (Refresh Rate above the game's
// own frame rate).
//
// Without IDs RT64 pairs each model with one in the previous frame by
// comparing position, orientation and screen position, and picks wrongly
// between similar models often enough to show: objects jitter back and
// forth, and parts flash. Tagging each object's matrix loads with a
// gEXMatrixGroup whose ID stays the same from frame to frame removes the
// guess.
//
// This game has no draw queue (the sequel added one). Models load their
// matrices through a family of small functions that convert the caller's
// float matrix to a fixed-point Mtx from the frame's pool (some cache it at
// float matrix + 0x40 for the rest of the frame) and write gSPMatrix straight
// into one of the frame's display lists: the main one (head at +0xD8 of the
// graphics state at *0x801257D0), the second one (+0xDC) or the small one
// (+0xE0). A hook in each, just before the gSPMatrix, writes a group to the
// same list:
//   - float matrix emitters: the float matrix's address is the ID. It sits at
//     the same address every frame for the same object. A float matrix that
//     produced more than one Mtx in a frame is shared scratch for several
//     objects, which says nothing about any one of them, so it stays on
//     RT64's automatic matching (the sequel learned this the hard way: one ID
//     for several objects made RT64 blend between them).
//   - ready-Mtx emitters: the Mtx's own address (an effect sprite's node for
//     the pooled ones func_80080C60 makes), unless it's in the per-frame
//     pool or loaded more than once a frame (shared, like a particle's) and
//     changed since the last.
//   - the per-view camera matrix: automatic, so nothing after it inherits an
//     object's ID.
// Groups never push: each replaces the top of RT64's group stack, which RT64
// resets every frame and which the frame clear sets to automatic matching
// first (btx_interp_frame_base). Repeats of an ID are paired in order
// (G_EX_ORDER_LINEAR).
//
// Every group costs 16 bytes in a display list the game sized for itself, so
// tagging stops well before a list is full (with one automatic group, so
// nothing inherits an object's ID); the game's own draws are never squeezed.
#include <cstdint>
#include <cstring>
#include <unordered_map>
#include <vector>

#include "recomp.h"

namespace {
    constexpr uint32_t kGfxStatePtr = 0x801257D0;
    constexpr uint32_t kIdAuto = 0xFFFFFFFFu; // G_EX_ID_AUTO
    constexpr uint32_t kGroupBytes = 16;

    // Frame slots at +0x90 + 0x18 * (frame index at +0xD0): list buffers at
    // +0x4 (main, 0x20000 bytes since display_list_room.cpp moved it; the game
    // never checks its length, so a cap here must leave room for everything
    // the game still adds after it: a 4-player match's main list is 0x5660
    // bytes untagged), +0x8 (second, 0x6000; the game itself stops adding to
    // it past 0x5C00) and +0xC (small, 0x400); the Mtx pool at +0x14 (0xC000).
    // Tag only while a list is under these.
    struct ListInfo {
        uint32_t head_field;  // in the graphics state
        uint32_t base_field;  // in the frame slot
        uint32_t tag_limit;   // bytes used, past which nothing more is tagged
    };
    constexpr ListInfo kLists[] = {
        { 0xD8, 0x4, 0x10000 },
        { 0xDC, 0x8, 0x4800 },
        { 0xE0, 0xC, 0x300 },
    };
    constexpr uint32_t kPoolField = 0x14;
    constexpr uint32_t kPoolSize = 0xC000;

    gpr kseg0(uint32_t address) {
        return (gpr)(int32_t)address;
    }

    float read_float(uint8_t* rdram, uint32_t address) {
        const int32_t word = MEM_W(0, kseg0(address));
        float value;
        std::memcpy(&value, &word, sizeof(value));
        return value;
    }

    gpr gfx_state(uint8_t* rdram) {
        return kseg0((uint32_t)MEM_W(0, kseg0(kGfxStatePtr)));
    }

    gpr frame_slot(uint8_t* rdram, gpr state) {
        uint32_t index = (uint16_t)MEM_HU(0xD0, state);
        return state + 0x90 + 0x18 * index;
    }

    bool in_pool(uint8_t* rdram, gpr state, uint32_t mtx) {
        for (uint32_t index = 0; index < 2; index++) {
            uint32_t base = (uint32_t)MEM_W(0x90 + 0x18 * index + kPoolField, state);
            if (mtx >= base && mtx < base + kPoolSize) {
                return true;
            }
        }
        return false;
    }

    // gEXMatrixGroupDecomposedNormal(id, push, G_MTX_MODELVIEW, G_EX_EDIT_NONE):
    // position, rotation, scale, skew, perspective and tiles always
    // interpolated, vertices and texcoords skipped, look-at automatic. Not
    // RT64's AUTO components (its default): AUTO position stops interpolating
    // on any frame where an object's speed jumps 10x over the last one, so
    // uneven per-frame motion flips between smoothed and snapped frames.
    uint32_t matrix_group_params(uint32_t id, bool push, bool rotation = true) {
        constexpr uint32_t kInterpolate = 1, kAuto = 2;
        const uint32_t order = (id == kIdAuto) ? 1u : 0u; // AUTO ordering for automatic, LINEAR for IDs
        return (push ? 1u : 0u) |   // push
            (0u << 1) |             // proj: modelview
            (1u << 2) |             // mode: decompose
            (kInterpolate << 3) |   // position
            ((rotation ? kInterpolate : 0u) << 5) | // rotation
            (kInterpolate << 7) |   // scale
            (kInterpolate << 9) |   // skew
            (kInterpolate << 11) |  // perspective
            (0u << 13) |            // vertices: skip
            (kInterpolate << 15) |  // tiles
            (order << 17) |         // ordering
            (0u << 19) |            // not editable
            (0u << 20) |            // aspect: auto
            (0u << 22) |            // texcoords: skip
            (kAuto << 24);          // look-at
    }

    // Per frame: float matrix -> the Mtx it produced (0 once it produced more
    // than one). Kept for the previous frame too, since a matrix that turned
    // out to be shared last frame shouldn't get an ID on its first use in
    // this one.
    struct Generation {
        std::unordered_map<uint32_t, uint32_t> source_mtx;
        std::unordered_map<uint32_t, uint32_t> ready_uses; // ready Mtx -> loads this frame
        std::unordered_map<uint32_t, uint64_t> ready_contents; // ready Mtx -> hash of its 64 bytes
    };
    Generation generations[2];
    int current = 0;
    // Ready Mtx loads two frames ago, for the shared-matrix rule below.
    std::unordered_map<uint32_t, uint32_t> ready_uses_before;

    uint32_t id_for_float_matrix(uint32_t source, uint32_t mtx) {
        Generation& now = generations[current];
        const Generation& last = generations[current ^ 1];
        auto it = now.source_mtx.find(source);
        if (it == now.source_mtx.end()) {
            now.source_mtx.emplace(source, mtx);
        }
        else if (it->second != mtx) {
            it->second = 0;
        }
        auto prev = last.source_mtx.find(source);
        const bool shared_now = (now.source_mtx[source] == 0);
        const bool shared_last = (prev != last.source_mtx.end()) && (prev->second == 0);
        return (shared_now || shared_last) ? kIdAuto : source;
    }

    // Per list, whether tagging has stopped this frame (list nearly full).
    bool list_stopped[3];

    void write_group(uint8_t* rdram, int list, uint32_t id, bool rotation = true) {
        if (list_stopped[list]) {
            return;
        }
        const ListInfo& info = kLists[list];
        const gpr state = gfx_state(rdram);
        const uint32_t base = (uint32_t)MEM_W(info.base_field, frame_slot(rdram, state));
        const uint32_t head = (uint32_t)MEM_W(info.head_field, state);
        if (head < base || head >= base + info.tag_limit + kGroupBytes) {
            // Not this frame's list (or already past the limit): leave it be.
            list_stopped[list] = true;
            return;
        }
        if (head + kGroupBytes > base + info.tag_limit) {
            // Nearly full: one automatic group, so what follows doesn't keep
            // the last object's ID, then no more this frame.
            id = kIdAuto;
            list_stopped[list] = true;
        }
        const gpr h = kseg0(head);
        MEM_W(0x0, h) = (int32_t)0x6400000Cu; // G_EX_MATRIXGROUP_V1
        MEM_W(0x4, h) = (int32_t)id;
        MEM_W(0x8, h) = (int32_t)matrix_group_params(id, false, rotation && (id != kIdAuto));
        MEM_W(0xC, h) = 0;
        MEM_W(info.head_field, state) = (int32_t)(head + kGroupBytes);
    }

    int list_index(uint32_t head_field) {
        return head_field == 0xD8 ? 0 : head_field == 0xDC ? 1 : 2;
    }
}

// A ready Mtx loaded more than once in a frame (this one or the last) may be
// shared by several draws, each under a different parent transform: a
// particle's or effect's local matrix, for instance. Its address says
// nothing about which draw is which, and giving all of them one ID made RT64
// pair particles with the wrong ones whenever their number or order changed
// (the cannon's particles flew all over the screen), so those stay on
// automatic matching.
//
// Except when it's the same as last frame: the level's scenery (buildings,
// lamp posts, barrels) has one Mtx per object, never changed, loaded once
// for each part of the model. On automatic matching, RT64 paired such an
// object coming into draw range with another of the same model leaving it,
// up to hundreds of units away, and for the interpolated frames it flew
// across the screen (flicker driving forward and back). Unchanged, its
// address is a safe ID: all its loads are the same matrix.
namespace {
    uint64_t matrix_hash(uint8_t* rdram, uint32_t mtx) {
        uint64_t hash = 0xCBF29CE484222325ull; // FNV-1a over the Mtx's 16 words
        for (uint32_t offset = 0; offset < 0x40; offset += 4) {
            hash = (hash ^ (uint32_t)MEM_W(offset, kseg0(mtx))) * 0x100000001B3ull;
        }
        return hash;
    }

    uint32_t id_for_ready_matrix(uint8_t* rdram, uint32_t mtx) {
        Generation& now = generations[current];
        const Generation& last = generations[current ^ 1];
        const uint32_t uses = ++now.ready_uses[mtx];
        const uint64_t contents = matrix_hash(rdram, mtx);
        now.ready_contents.emplace(mtx, contents);
        auto prev = last.ready_uses.find(mtx);
        const bool shared_last = (prev != last.ready_uses.end()) && (prev->second > 1);
        if (uses == 1 && !shared_last) {
            return mtx;
        }
        auto prev_contents = last.ready_contents.find(mtx);
        const bool unchanged = (prev_contents != last.ready_contents.end()) && (prev_contents->second == contents);
        if (unchanged) {
            return mtx;
        }
        // Moving and loaded several times a frame: one object drawn in parts
        // (flying debris, burning wreckage) keeps the same number of parts
        // from frame to frame, and keeps its ID. On automatic matching RT64
        // swapped identical pieces with each other, and the explosions'
        // flying debris flickered. Anything whose count changes stays
        // automatic, as round 5 had it for all of them.
        auto before = ready_uses_before.find(mtx);
        const bool stable = (prev != last.ready_uses.end()) && (before != ready_uses_before.end()) &&
            (prev->second == before->second) && (uses <= prev->second);
        return stable ? mtx : kIdAuto;
    }
}

// Small flames and scorch glows left where a shot hit (func_8010BFDC) are game
// objects of their own, each drawn through the same scratch float matrix on
// the stack. Several at once left them all on automatic matching, and with
// some only 3 to 8 units apart, RT64 swapped them. The object says which is
// which; an object that starts over or is somewhere else is a new flame in
// the same memory, and gets a new ID.
namespace {
    struct Flame {
        uint32_t id;
        uint8_t stage;   // at +0x30, counts up over the flame's life
        float x, y, z;   // at +0x10
    };
    std::unordered_map<uint32_t, Flame> flames;
    uint32_t next_flame_id = 0;
    uint32_t next_float_id = 0;
    constexpr float kFlameMaxMove = 64.0f;
}

// func_8010BFDC, just before it loads the flame's matrix: the object in $s4.
extern "C" void btx_interp_flame(uint8_t* rdram, uint32_t object) {
    const uint8_t stage = (uint8_t)MEM_BU(0x30, kseg0(object));
    const float x = read_float(rdram, object + 0x10), y = read_float(rdram, object + 0x14), z = read_float(rdram, object + 0x18);
    auto [it, added] = flames.try_emplace(object);
    Flame& flame = it->second;
    const float dx = x - flame.x, dy = y - flame.y, dz = z - flame.z;
    if (added || (stage < flame.stage) || (dx * dx + dy * dy + dz * dz > kFlameMaxMove * kFlameMaxMove)) {
        // IDs of their own, apart from the sprites' and the pooled ones'.
        flame.id = 0x30000000u | (next_flame_id++ & 0x0FFFFFFFu);
    }
    flame.stage = stage;
    flame.x = x;
    flame.y = y;
    flame.z = z;
    next_float_id = flame.id;
}

// Float matrix emitters, just before the gSPMatrix: the float matrix and the
// Mtx made from it.
//
// Not for a projection load (the camera, which the flames load between their
// own matrix and drawing): RT64 gives a model matrix the group that's current
// when it's drawn, not when it's loaded, so a group here would replace the
// object's own with one that every object drawn under that camera shares.
extern "C" void btx_interp_float_matrix(uint8_t* rdram, uint32_t head_field, uint32_t source, uint32_t mtx, uint32_t flags) {
    constexpr uint32_t kProjection = 0x01; // G_MTX_PROJECTION (F3DEX 1.x)
    if (flags & kProjection) {
        return;
    }
    if (next_float_id != 0) {
        write_group(rdram, list_index(head_field), next_float_id);
        next_float_id = 0;
        return;
    }
    write_group(rdram, list_index(head_field), id_for_float_matrix(source, mtx));
}

// Effect sprites (fire, smoke, from func_80080C60) are camera-facing, their
// matrices built in the per-frame pool, all with the same model: on automatic
// matching RT64 paired them with each other whenever the camera moved them
// around (the death camera's orbit), and they flickered in and out between
// game frames. The function draws them from a list it rebuilds every frame,
// so nothing in the game keeps a sprite at one address, but each list node
// has the sprite's world position (floats at +0x4/+0x8/+0xC): a sprite is
// paired with the one from last frame closest to where that one was heading
// (unaffected by the camera), and keeps its ID. New sprites get new IDs.
//
// Fireballs flying apart from an explosion can be nearer to where another one
// was heading than to their own, and swapped places. So a sprite is known by
// the game object that queued it, where that's known: the object, the place
// in the code that queued it (one object can queue several kinds) and which
// of the sprites queued there it is. Position only decides for the rest, and
// whether the object's memory now holds another effect somewhere else.
namespace {
    struct Sprite {
        uint64_t owner;   // 0: not known
        float x, y, z;
        float vx, vy, vz; // movement over the last frame (0 for a new one)
        bool tracked;     // paired with one last frame, so the velocity is known
        uint32_t id;
        bool claimed;
    };
    std::vector<Sprite> sprites_now, sprites_last;
    uint32_t next_sprite_id = 0;
    uint32_t next_ready_id = 0;
    std::unordered_map<uint32_t, uint64_t> node_owners;    // queued node -> its sprite's owner
    std::unordered_map<uint64_t, uint32_t> owner_sprites;  // sprites queued so far this frame
    uint64_t queuing_owner = 0;

    // How far a sprite may be from where it was heading (its last position
    // plus its last movement) and still be the same one. Smoke drifts a few
    // units a frame; fireballs thrown off an explosion move fast but
    // steadily. A sprite seen once has no velocity yet: it gets twice the
    // room.
    constexpr float kSpriteMaxMiss = 64.0f;
    // The same object's: only to notice its memory was used again for another
    // effect. RT64 itself doesn't interpolate a move of more than this.
    constexpr float kOwnedSpriteMaxMiss = 256.0f;
    constexpr uint32_t kFirstEffectNode = 0x801C0BC0;

    void next_sprite_generation() {
        sprites_last.swap(sprites_now);
        sprites_now.clear();
        for (Sprite& sprite : sprites_last) {
            sprite.claimed = false;
        }
    }
}

// func_800830DC and func_80084F90, at their start: the object in $s2 and who called.
extern "C" void btx_interp_effect_owner(uint32_t object, uint32_t caller) {
    // Objects are in RDRAM (KSEG0), and so is the code: 23 bits of each tell them apart.
    queuing_owner = (1ull << 63) | ((uint64_t)(object & 0x7FFFFF) << 32) | ((uint64_t)(caller & 0x7FFFFF) << 9);
}

// func_80080910, when it has a node for the sprite.
extern "C" void btx_interp_effect_queued(uint32_t node) {
    if (node == kFirstEffectNode) {
        // The game starts over with the first node every frame.
        node_owners.clear();
        owner_sprites.clear();
    }
    node_owners[node] = (queuing_owner != 0) ? (queuing_owner | (owner_sprites[queuing_owner]++ & 0x1FF)) : 0;
}

// func_80080C60, just before its gSPMatrix: the sprite's list node in $s1.
extern "C" void btx_interp_effect_sprite(uint8_t* rdram, uint32_t node) {
    const float x = read_float(rdram, node + 0x4);
    const float y = read_float(rdram, node + 0x8);
    const float z = read_float(rdram, node + 0xC);
    const auto known = node_owners.find(node);
    const uint64_t owner = (known != node_owners.end()) ? known->second : 0;
    Sprite* best = nullptr;
    float best_distance = 0.0f;
    for (Sprite& sprite : sprites_last) {
        if (sprite.claimed || sprite.owner != owner) {
            continue;
        }
        const float dx = sprite.x + sprite.vx - x, dy = sprite.y + sprite.vy - y, dz = sprite.z + sprite.vz - z;
        const float distance = dx * dx + dy * dy + dz * dz;
        const float room = (owner != 0) ? kOwnedSpriteMaxMiss : (sprite.tracked ? kSpriteMaxMiss : 2.0f * kSpriteMaxMiss);
        if ((distance <= room * room) && ((best == nullptr) || (distance < best_distance))) {
            best = &sprite;
            best_distance = distance;
        }
    }
    Sprite sprite{ owner, x, y, z, 0.0f, 0.0f, 0.0f, false, 0, false };
    if (best != nullptr) {
        best->claimed = true;
        sprite.id = best->id;
        sprite.vx = x - best->x;
        sprite.vy = y - best->y;
        sprite.vz = z - best->z;
        sprite.tracked = true;
    }
    else {
        // IDs of their own, below the addresses used as IDs elsewhere.
        sprite.id = 0x10000000u | (next_sprite_id++ & 0x0FFFFFFFu);
    }
    sprites_now.push_back(sprite);
    const uint32_t id = sprite.id;
    next_ready_id = id;
}

// Ready Mtx from the per-frame pool: the tanks. Each tank's hull and turret
// matrices are built in the pool every frame (logged: the player's tank, two
// pooled Mtx loaded about 12 times a frame, one per part), so their address
// says nothing, and on automatic matching their rotation wasn't interpolated:
// turning, the player's tank snapped once a game frame while the camera
// turned smoothly, the jitter at the display rate. As the sequel's port gives
// its tanks their object's ID (btgarecomp round 145), each pooled Mtx is
// paired here with the one from last frame closest to where that one was
// heading (its translation, plus its last movement), and keeps its ID, with
// rotation interpolated. Every load of the same Mtx in a frame is the same
// object, so gets the same ID; a hull and turret at the same spot are paired
// in the order they're loaded. New ones get new IDs.
namespace {
    struct Pooled {
        uint32_t mtx;
        float x, y, z;
        float vx, vy, vz;
        bool tracked;
        uint32_t id;
        bool claimed;
    };
    std::vector<Pooled> pooled_now, pooled_last;
    uint32_t next_pooled_id = 0;

    // A tank moves about 30 units in a 4-VI frame; a shell (not pooled) 110.
    constexpr float kPooledMaxMiss = 64.0f;

    // An Mtx element's value: integer halves at 0x00-0x1F, fractions at 0x20-0x3F.
    float mtx_element(uint8_t* rdram, uint32_t mtx, int index) {
        const uint32_t shift = (index & 1) ? 0 : 16;
        const int32_t whole = (int16_t)((uint32_t)MEM_W((index / 2) * 4, kseg0(mtx)) >> shift);
        const uint32_t fraction = (uint16_t)((uint32_t)MEM_W(0x20 + (index / 2) * 4, kseg0(mtx)) >> shift);
        return (float)whole + (float)fraction / 65536.0f;
    }

    void next_pooled_generation() {
        pooled_last.swap(pooled_now);
        pooled_now.clear();
        for (Pooled& p : pooled_last) {
            p.claimed = false;
        }
    }

    uint32_t id_for_pooled_matrix(uint8_t* rdram, uint32_t mtx) {
        for (const Pooled& p : pooled_now) {
            if (p.mtx == mtx) {
                return p.id;
            }
        }
        const float x = mtx_element(rdram, mtx, 12), y = mtx_element(rdram, mtx, 13), z = mtx_element(rdram, mtx, 14);
        Pooled* best = nullptr;
        float best_distance = 0.0f;
        for (Pooled& p : pooled_last) {
            if (p.claimed) {
                continue;
            }
            const float dx = p.x + p.vx - x, dy = p.y + p.vy - y, dz = p.z + p.vz - z;
            const float distance = dx * dx + dy * dy + dz * dz;
            const float room = p.tracked ? kPooledMaxMiss : 2.0f * kPooledMaxMiss;
            // Strictly closer: of two at the same spot (hull, turret), the first loaded.
            if ((distance <= room * room) && ((best == nullptr) || (distance < best_distance))) {
                best = &p;
                best_distance = distance;
            }
        }
        Pooled entry{ mtx, x, y, z, 0.0f, 0.0f, 0.0f, false, 0, false };
        if (best != nullptr) {
            best->claimed = true;
            entry.id = best->id;
            entry.vx = x - best->x;
            entry.vy = y - best->y;
            entry.vz = z - best->z;
            entry.tracked = true;
        }
        else {
            // IDs of their own, apart from the sprites' (0x10000000) and below
            // the addresses used as IDs elsewhere.
            entry.id = 0x20000000u | (next_pooled_id++ & 0x0FFFFFFFu);
        }
        pooled_now.push_back(entry);
        return entry.id;
    }
}

// Ready-Mtx emitters: the Mtx's address is the object's; pooled ones are
// tracked (above).
extern "C" void btx_interp_ready_matrix(uint8_t* rdram, uint32_t head_field, uint32_t mtx) {
    if (next_ready_id != 0) {
        // An effect sprite: the game gives each a new random spin every
        // frame (the fire's flicker), so its rotation is this frame's, not
        // turned through the angles in between.
        write_group(rdram, list_index(head_field), next_ready_id, false);
        next_ready_id = 0;
        return;
    }
    const bool pooled = in_pool(rdram, gfx_state(rdram), mtx);
    write_group(rdram, list_index(head_field), pooled ? id_for_pooled_matrix(rdram, mtx) : id_for_ready_matrix(rdram, mtx));
}

// The per-view camera matrix: automatic matching from here on.
extern "C" void btx_interp_auto(uint8_t* rdram, uint32_t head_field) {
    write_group(rdram, list_index(head_field), kIdAuto);
}

// src/game/marker_interp.cpp
void btx_markers_new_frame();
extern "C" void btx_perf_frame(); // src/game/perf.cpp (Android only)

// src/game/cutscene_letterbox.cpp
uint32_t btx_cutscene_letterbox(uint8_t* rdram, uint32_t clear_start, uint32_t head);

// End of the frame clear (func_8007DC5C, head at 0x24($fp)), the first thing
// in the frame's master display list: enable RT64's extended GBI, set the
// base group to automatic matching with the components above (for
// everything drawn without one of the emitters: terrain and effects), and
// start a new generation. Then the cutscene letterbox, if any.
extern "C" void btx_interp_frame_base(uint8_t* rdram, recomp_context* ctx) {
    current ^= 1;
    generations[current].source_mtx.clear();
    ready_uses_before = std::move(generations[current].ready_uses);
    generations[current].ready_uses.clear();
    generations[current].ready_contents.clear();
    next_sprite_generation();
    next_pooled_generation();
    btx_markers_new_frame();
    btx_perf_frame();
    for (bool& stopped : list_stopped) {
        stopped = false;
    }
    const gpr frame = ctx->r30;
    const gpr h = kseg0((uint32_t)MEM_W(0x24, frame));
    MEM_W(0x00, h) = (int32_t)0x00525464u; // gEXEnable (F3DEX 1.x: G_SPNOOP is 0x00)
    MEM_W(0x04, h) = (int32_t)0x10000064u;
    MEM_W(0x08, h) = (int32_t)0x6400000Cu; // gEXMatrixGroup, no push: replaces the base entry
    MEM_W(0x0C, h) = (int32_t)kIdAuto;
    MEM_W(0x10, h) = (int32_t)matrix_group_params(kIdAuto, false);
    MEM_W(0x14, h) = 0;
    uint32_t head = (uint32_t)h + 0x18;

    // The clear starts by setting segment 0 (G_MOVEWORD 0xBC000006).
    uint32_t clear_start = (uint32_t)h;
    for (int i = 0; i < 64; i++) {
        if ((uint32_t)MEM_W(0, kseg0(clear_start - 8)) == 0xBC000006u) {
            clear_start -= 8;
            break;
        }
        clear_start -= 8;
    }
    if ((uint32_t)MEM_W(0, kseg0(clear_start)) != 0xBC000006u) {
        clear_start = (uint32_t)h;
    }
    head = btx_cutscene_letterbox(rdram, clear_start, head);
    MEM_W(0x24, frame) = (int32_t)head;
}
