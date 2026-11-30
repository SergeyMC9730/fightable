//          Sergei Baigerov 2024 - 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#include <fightable/block.h>
#include <fightable/block_library.h>
#include <fightable/level.h>
#include <fightable/renderer.h>
#include <fightable/state.h>
#include <fightable/tilemap.h>
#include <rlgl.h>

#include <algorithm>
#include <array>
#include <list>
#include <map>
#include <optional>
#include <utility>
#include <vector>

namespace {
constexpr int chunk_size = 16;
constexpr size_t texture_limit = 48;

// Coordinates are ordered by row, then column.
using ChunkKey = std::pair<int, int>;

struct Tile {
    frendered_object base;
    unsigned short id;
    unsigned char light;
    unsigned int draw_order;

    bool operator==(const Tile &other) const {
        return base.block_x == other.base.block_x && base.block_y == other.base.block_y &&
               base.tile_x == other.base.tile_x && base.tile_y == other.base.tile_y &&
               base.flipped_x == other.base.flipped_x && base.flipped_y == other.base.flipped_y &&
               light == other.light;
    }
};

struct Chunk {
    std::vector<Tile> tiles;
    std::vector<size_t> lights;
};

// OpenGL ES 2 raylib does not query its active framebuffer.
unsigned int current_framebuffer() {
    if (__state.r2dpointer > 0 && __state.r2dpointer <= R2D_STACK_SIZE) {
        return __state.r2dstack[__state.r2dpointer - 1].id;
    }
    return rlGetActiveFramebuffer();
}

void unload_world_texture(RenderTexture2D texture) {
    unsigned int framebuffer = current_framebuffer();
    UnloadRenderTexture(texture);
    rlEnableFramebuffer(framebuffer);
}

template<typename Texture, void (*Unload)(Texture)>
struct TextureCache {
    struct Entry {
        Texture texture;
        unsigned long long used;
    };

    std::map<ChunkKey, Entry> entries;
    unsigned long long clock = 0;

    ~TextureCache() { clear(); }

    void clear() {
        if (!entries.empty()) rlDrawRenderBatchActive();
        for (const auto &entry : entries) Unload(entry.second.texture);
        entries.clear();
    }

    void erase(ChunkKey key) {
        auto it = entries.find(key);
        if (it == entries.end()) return;
        rlDrawRenderBatchActive();
        Unload(it->second.texture);
        entries.erase(it);
    }

    // Evict before drawing, while no cached texture is queued in the batch.
    template<typename Load>
    const Texture &get(ChunkKey key, Load load) {
        auto it = entries.find(key);
        if (it == entries.end()) {
            if (entries.size() == texture_limit) {
                auto oldest = std::min_element(entries.begin(), entries.end(), [](const auto &a, const auto &b) {
                    return a.second.used < b.second.used;
                });
                erase(oldest->first);
            }
            it = entries.emplace(key, Entry{load(), 0}).first;
        }
        it->second.used = ++clock;
        return it->second.texture;
    }
};

int floor_div(int value, int divisor) {
    return value / divisor - (value % divisor < 0);
}

std::list<flevel_render_cache *> active_caches;
}

struct flevel_render_cache {
    flevel_render_cache() { active_caches.push_back(this); }
    ~flevel_render_cache() { active_caches.remove(this); }

    std::map<ChunkKey, Chunk> chunks;
    std::optional<IVector2> start;
    TextureCache<RenderTexture2D, unload_world_texture> world;
    TextureCache<Texture2D, UnloadTexture> minimap;
    bool workbench = false;
    Texture2D atlas{};
    IVector2 tile_size{};
};

void _fLevelClearRenderCache(flevel *level) {
    delete level->render_cache;
    level->render_cache = nullptr;
}

void _fLevelUnloadCachedTextures(void) {
    for (auto *cache : active_caches) {
        cache->world.clear();
        cache->minimap.clear();
    }
}

static flevel_render_cache &get_cache(flevel *level) {
    if (level->render_cache && !level->render_cache_dirty) return *level->render_cache;
    if (!level->render_cache) level->render_cache = new flevel_render_cache{};

    auto &cache = *level->render_cache;
    std::map<ChunkKey, Chunk> next;
    std::array<unsigned short, 256 * 256> block_ids;
    block_ids.fill(INVALID_BLOCK_ID);
    fblock_listing *listing = _fBlockGetAvailable();
    for (unsigned short id = 0; id < listing->total; ++id) {
        const auto &base = listing->blocks[id].base;
        auto &slot = block_ids[base.tile_y * 256 + base.tile_x];
        if (slot == INVALID_BLOCK_ID) slot = id;
    }
    cache.start.reset();
    for (unsigned int i = 0; i < level->data_size; ++i) {
        const auto &block = level->objects[i];
        unsigned short id = block_ids[block.base.tile_y * 256 + block.base.tile_x];
        if (id == INVALID_BLOCK_ID || id == BLOCK_AIR) continue;
        int x = block.base.block_x;
        int y = block.base.block_y;
        if (id == BLOCK_START) cache.start = IVector2{x, y};
        auto &chunk = next[{floor_div(y, chunk_size), floor_div(x, chunk_size)}];
        if (listing->meta[id].light_level) chunk.lights.push_back(chunk.tiles.size());
        chunk.tiles.push_back({block.base, id, listing->meta[id].light_level, i});
    }

    // Keep chunks reached only by the workbench shadow addressable too.
    std::vector<ChunkKey> shadow_chunks;
    for (const auto &[key, chunk] : next) {
        auto [row, col] = key;
        for (const auto &tile : chunk.tiles) {
            bool right = tile.base.block_x + 1 == (col + 1) * chunk_size;
            bool bottom = tile.base.block_y + 1 == (row + 1) * chunk_size;
            if (right) shadow_chunks.emplace_back(row, col + 1);
            if (bottom) shadow_chunks.emplace_back(row + 1, col);
            if (right && bottom) shadow_chunks.emplace_back(row + 1, col + 1);
        }
    }
    for (auto key : shadow_chunks) next.try_emplace(key);

    for (const auto &[key, old] : cache.chunks) {
        auto current = next.find(key);
        if (current != next.end() && current->second.tiles == old.tiles) continue;
        cache.minimap.erase(key);
        cache.world.erase(key);
        if (cache.workbench) {
            auto [row, col] = key;
            // The one-pixel editor shadow can enter these neighboring chunks.
            cache.world.erase({row + 1, col});
            cache.world.erase({row, col + 1});
            cache.world.erase({row + 1, col + 1});
        }
    }
    if (cache.workbench) {
        for (const auto &[key, chunk] : next) {
            if (cache.chunks.count(key) || chunk.tiles.empty()) continue;
            auto [row, col] = key;
            cache.world.erase({row + 1, col});
            cache.world.erase({row, col + 1});
            cache.world.erase({row + 1, col + 1});
        }
    }
    cache.chunks.swap(next);
    level->render_cache_dirty = false;
    return cache;
}

static auto visible_chunks(const flevel_render_cache &cache, IRectangle viewport, IVector2 offset,
                           int width, int height, bool include_shadows = false) {
    std::vector<std::map<ChunkKey, Chunk>::const_iterator> visible;
    if (viewport.width <= 0 || viewport.height <= 0) return visible;

    int top = floor_div(viewport.y - offset.y, height);
    int bottom = floor_div(viewport.y + viewport.height - 1 - offset.y, height);
    int left = floor_div(viewport.x - offset.x, width);
    int right = floor_div(viewport.x + viewport.width - 1 - offset.x, width);
    for (int row = top; row <= bottom; ++row) {
        auto it = cache.chunks.lower_bound({row, left});
        while (it != cache.chunks.end() && it->first.first == row && it->first.second <= right) {
            if (include_shadows || !it->second.tiles.empty()) visible.push_back(it);
            ++it;
        }
    }
    return visible;
}

static RenderTexture2D bake_world(const flevel_render_cache &cache, const flevel *level,
                                  ChunkKey key, const Chunk &chunk) {
    auto [row, col] = key;
    int tx = cache.tile_size.x;
    int ty = cache.tile_size.y;
    int origin_x = col * chunk_size * tx;
    int origin_y = row * chunk_size * ty;
    unsigned int framebuffer = current_framebuffer();
    RenderTexture2D texture = LoadRenderTexture(chunk_size * tx, chunk_size * ty);
    bool complete = IsRenderTextureValid(texture) && rlFramebufferComplete(texture.id);
    if (!complete) UnloadRenderTexture(texture);
    rlEnableFramebuffer(framebuffer);
    if (!complete) return {};

    BeginTextureModeStacked(texture);
    ClearBackground(BLANK);
    // Store premultiplied color with source-over alpha in the transparent target.
    rlSetBlendFactorsSeparate(RL_SRC_ALPHA, RL_ONE_MINUS_SRC_ALPHA, RL_ONE,
                              RL_ONE_MINUS_SRC_ALPHA, RL_FUNC_ADD, RL_FUNC_ADD);
    BeginBlendMode(BLEND_CUSTOM_SEPARATE);

    auto draw_tile = [&](const Tile &tile) {
        IVector2 pos{tile.base.block_x * tx - origin_x, tile.base.block_y * ty - origin_y};
        IVector2 atlas{tile.base.tile_x, tile.base.tile_y};
        if (cache.workbench) {
            _fTilemapDraw(level->tilemap, {pos.x + 1, pos.y + 1}, atlas,
                          tile.base.flipped_x, tile.base.flipped_y, BLACK);
        }
        _fTilemapDraw(level->tilemap, pos, atlas, tile.base.flipped_x, tile.base.flipped_y, WHITE);
    };

    if (cache.workbench) {
        std::vector<const Tile *> tiles;
        for (const auto &tile : chunk.tiles) tiles.push_back(&tile);
        for (ChunkKey neighbor : {ChunkKey{row - 1, col - 1}, {row - 1, col}, {row, col - 1}}) {
            auto it = cache.chunks.find(neighbor);
            if (it == cache.chunks.end()) continue;
            for (const auto &tile : it->second.tiles) {
                if ((tile.base.block_x + 1) * tx >= origin_x &&
                    (tile.base.block_y + 1) * ty >= origin_y) tiles.push_back(&tile);
            }
        }
        std::sort(tiles.begin(), tiles.end(), [](const Tile *a, const Tile *b) {
            return a->draw_order < b->draw_order;
        });
        for (const auto *tile : tiles) draw_tile(*tile);
    } else {
        for (const auto &tile : chunk.tiles) draw_tile(tile);
    }

    EndBlendMode();
    EndTextureModeStacked();
    return texture;
}

bool _fLevelDrawCachedTiles(flevel *level, IVector2 offset, IRectangle viewport) {
    if (!level->objects || !level->data_size) {
        if (level->render_cache_dirty) _fLevelClearRenderCache(level);
        return true;
    }
    auto &cache = get_cache(level);
    IVector2 size = level->tilemap->tile_size;
    const auto &crop = level->render_crop_area;
    bool clipped = crop.width > 0 && crop.height > 0;
    IRectangle visible_area = viewport;
    if (clipped) {
        int left = std::max(viewport.x, static_cast<int>(crop.x));
        int top = std::max(viewport.y, static_cast<int>(crop.y));
        int right = std::min(viewport.x + viewport.width, static_cast<int>(crop.x) + static_cast<int>(crop.width));
        int bottom = std::min(viewport.y + viewport.height, static_cast<int>(crop.y) + static_cast<int>(crop.height));
        visible_area = {left, top, right - left, bottom - top};
    }
    if (cache.workbench != level->in_workbench_mode || cache.atlas.id != level->tilemap->texture.id ||
        cache.tile_size.x != size.x || cache.tile_size.y != size.y) {
        cache.world.clear();
        cache.workbench = level->in_workbench_mode;
        cache.atlas = level->tilemap->texture;
        cache.tile_size = size;
    }
    if (size.x <= 0 || size.y <= 0) return false;

    int width = size.x * chunk_size;
    int height = size.y * chunk_size;
    auto visible = visible_chunks(cache, visible_area, offset, width, height, cache.workbench);
    if (visible.size() > texture_limit) return false;
    for (auto it : visible) {
        const auto &texture = cache.world.get(it->first, [&] {
            return bake_world(cache, level, it->first, it->second);
        });
        if (!IsRenderTextureValid(texture)) {
            cache.world.erase(it->first);
            return false;
        }
    }

    if (clipped) BeginScissorMode(crop.x, crop.y, crop.width, crop.height);
    BeginBlendMode(BLEND_ALPHA_PREMULTIPLY);
    for (auto it : visible) {
        auto [row, col] = it->first;
        const auto &texture = cache.world.entries.at(it->first).texture;
        _fDrawRenderTexture(texture, {static_cast<float>(offset.x + col * width),
                                      static_cast<float>(offset.y + row * height)},
                            WHITE, 1.f, {}, {});
        int x = offset.x + col * width;
        int y = offset.y + row * height;
        if (x >= visible_area.x && y >= visible_area.y &&
            x + width <= visible_area.x + visible_area.width &&
            y + height <= visible_area.y + visible_area.height) {
            level->objects_rendered += it->second.tiles.size();
        } else {
            for (const auto &tile : it->second.tiles) {
                int tx = offset.x + tile.base.block_x * size.x;
                int ty = offset.y + tile.base.block_y * size.y;
                if (tx < visible_area.x + visible_area.width && ty < visible_area.y + visible_area.height &&
                    tx + size.x > visible_area.x && ty + size.y > visible_area.y) {
                    ++level->objects_rendered;
                }
            }
        }
    }
    EndBlendMode();
    if (clipped) EndScissorMode();

    // Lighting is still drawn in screen space after the entities.
    IRectangle light_area = {viewport.x - 1, viewport.y - 1, viewport.width + 2, viewport.height + 2};
    for (auto it : visible_chunks(cache, light_area, offset, width, height)) {
        for (size_t index : it->second.lights) {
            const auto &tile = it->second.tiles[index];
            int x = offset.x + tile.base.block_x * size.x;
            int y = offset.y + tile.base.block_y * size.y;
            if (x > viewport.width || y > viewport.height || x + size.x < 0 || y + size.y < 0) continue;
            RSBAddElement_lls(level->light_sources, {{x, y}, {255, 255, 255, tile.light}});
        }
    }
    return true;
}

bool _fLevelDrawCachedMap(flevel *level, IRectangle frame, IVector2 *start, fLDPResult *result) {
    auto &cache = get_cache(level);
    IVector2 offset{frame.x - static_cast<int>(level->camera.target.x),
                    frame.y - static_cast<int>(level->camera.target.y)};
    auto visible = visible_chunks(cache, frame, offset, chunk_size, chunk_size);
    if (visible.size() > texture_limit) return false;
    for (auto it : visible) {
        int row = it->first.first;
        int col = it->first.second;
        const auto &texture = cache.minimap.get(it->first, [&] {
            std::array<Color, chunk_size * chunk_size> pixels{};
            for (const auto &tile : it->second.tiles) {
                int x = tile.base.block_x - col * chunk_size;
                int y = tile.base.block_y - row * chunk_size;
                pixels[y * chunk_size + x] = _fLevelMapColor(tile.id);
            }
            return LoadTextureFromImage({pixels.data(), chunk_size, chunk_size, 1, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8});
        });
        if (!IsTextureValid(texture)) {
            cache.minimap.erase(it->first);
            return false;
        }
    }

    for (auto it : visible) {
        auto [row, col] = it->first;
        int x = offset.x + col * chunk_size;
        int y = offset.y + row * chunk_size;
        int left = std::max(x, frame.x);
        int top = std::max(y, frame.y);
        int right = std::min(x + chunk_size, frame.x + frame.width);
        int bottom = std::min(y + chunk_size, frame.y + frame.height);
        DrawTextureRec(cache.minimap.entries.at(it->first).texture,
                       {static_cast<float>(left - x), static_cast<float>(top - y),
                        static_cast<float>(right - left), static_cast<float>(bottom - top)},
                       {static_cast<float>(left), static_cast<float>(top)}, WHITE);
    }

    if (cache.start) {
        *start = {offset.x + cache.start->x, offset.y + cache.start->y};
        result->has_startpos = 1;
    }
    return true;
}
