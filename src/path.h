#pragma once

#include "main.h"

const int NearbyTiles[][2] = {{1,-1}, {2,0}, {1,1}, {0,2}, {-1,1}, {-2,0}, {-1,-1}, {0,-2}};
const int BaseOffsetX[] = { 1, 2, 1, 0, -1, -2, -1,  0, 0}; // Path::find offset
const int BaseOffsetY[] = {-1, 0, 1, 2,  1,  0, -1, -2, 0}; // Path::find offset
const int NearOffsetX[] = {1, 1, -1, -1, 0};
const int NearOffsetY[] = {-1, 1, 1, -1, 0};
const int MaxTableRange = 8;
const int TableRange[] = {1, 9, 25, 49, 81, 121, 169, 225, 289};

const int TableOffsetX[] = {
     0,  1,  2,  1,  0, -1, -2,  -1,   0,   2,   2,  -2,  -2,   1,   3,   3,   1,  -1,  -3,  -3,
    -1,  4, -4,  0,  0,  1,  2,   3,   4,   5,   5,   4,   3,   2,   1,  -1,  -2,  -3,  -4,  -5,
    -5, -4, -3, -2, -1,  0,  6,   0,  -6,   0,   1,   2,   3,   4,   5,   6,   7,   8,   7,   6,
     5,  4,  3,  2,  1,  0, -1,  -2,  -3,  -4,  -5,  -6,  -7,  -8,  -7,  -6,  -5,  -4,  -3,  -2,
    -1,  0,  1,  2,  3,  4,  5,   6,   7,   8,   9,  10,   9,   8,   7,   6,   5,   4,   3,   2,
     1,  0, -1, -2, -3, -4, -5,  -6,  -7,  -8,  -9, -10,  -9,  -8,  -7,  -6,  -5,  -4,  -3,  -2,
    -1,  0,  1,  2,  3,  4,  5,   6,   7,   8,   9,  10,  11,  12,  11,  10,   9,   8,   7,   6,
     5,  4,  3,  2,  1,  0, -1,  -2,  -3,  -4,  -5,  -6,  -7,  -8,  -9, -10, -11, -12, -11, -10,
    -9, -8, -7, -6, -5, -4, -3,  -2,  -1,   0,   1,   2,   3,   4,   5,   6,   7,   8,   9,  10,
    11, 12, 13, 14, 13, 12, 11,  10,   9,   8,   7,   6,   5,   4,   3,   2,   1,   0,  -1,  -2,
    -3, -4, -5, -6, -7, -8, -9, -10, -11, -12, -13, -14, -13, -12, -11, -10,  -9,  -8,  -7,  -6,
    -5, -4, -3, -2, -1,  0,  1,   2,   3,   4,   5,   6,   7,   8,   9,  10,  11,  12,  13,  14,
    15, 16, 15, 14, 13, 12, 11,  10,   9,   8,   7,   6,   5,   4,   3,   2,   1,   0,  -1,  -2,
    -3, -4, -5, -6, -7, -8, -9, -10, -11, -12, -13, -14, -15, -16, -15, -14, -13, -12, -11, -10,
    -9, -8, -7, -6, -5, -4, -3,  -2,  -1,
};

const int TableOffsetY[] = {
     0,  -1,   0,   1,   2,   1,   0,  -1,  -2,  -2,   2,   2,  -2,  -3, -1,  1,  3,  3,  1, -1,
    -3,   0,   0,   4,  -4,  -5,  -4,  -3,  -2,  -1,   1,   2,   3,   4,  5,  5,  4,  3,  2,  1,
    -1,  -2,  -3,  -4,  -5,   6,   0,  -6,   0,  -8,  -7,  -6,  -5,  -4, -3, -2, -1,  0,  1,  2,
     3,   4,   5,   6,   7,   8,   7,   6,   5,   4,   3,   2,   1,   0, -1, -2, -3, -4, -5, -6,
    -7, -10,  -9,  -8,  -7,  -6,  -5,  -4,  -3,  -2,  -1,   0,   1,   2,  3,  4,  5,  6,  7,  8,
     9,  10,   9,   8,   7,   6,   5,   4,   3,   2,   1,   0,  -1,  -2, -3, -4, -5, -6, -7, -8,
    -9, -12, -11, -10,  -9,  -8,  -7,  -6,  -5,  -4,  -3,  -2,  -1,   0,  1,  2,  3,  4,  5,  6,
     7,   8,   9,  10,  11,  12,  11,  10,   9,   8,   7,   6,   5,   4,  3,  2,  1,  0, -1, -2,
    -3,  -4,  -5,  -6,  -7,  -8,  -9, -10, -11, -14, -13, -12, -11, -10, -9, -8, -7, -6, -5, -4,
    -3,  -2,  -1,   0,   1,   2,   3,   4,   5,   6,   7,   8,   9,  10, 11, 12, 13, 14, 13, 12,
    11,  10,   9,   8,   7,   6,   5,   4,   3,   2,   1,   0,  -1,  -2, -3, -4, -5, -6, -7, -8,
    -9, -10, -11, -12, -13, -16, -15, -14, -13, -12, -11, -10,  -9,  -8, -7, -6, -5, -4, -3, -2,
    -1,   0,   1,   2,   3,   4,   5,   6,   7,   8,   9,  10,  11,  12, 13, 14, 15, 16, 15, 14,
    13,  12,  11,  10,   9,   8,   7,   6,   5,   4,   3,   2,   1,   0, -1, -2, -3, -4, -5, -6,
    -7,  -8,  -9, -10, -11, -12, -13, -14, -15,
};

enum PathFlag {
    PATH_STEP_COST = 0x1, // Flat cost of +1 per step instead of hex_cost, other costs still apply.
    PATH_ROADS_ONLY = 0x2, // Skip tiles that have neither a road nor a base.
    PATH_NO_FUNGUS = 0x4, // Skip fungus tiles.
    PATH_MIN_COST = 0x8, // Raise the hex_cost of each step to at least move_rate_roads - 1.
    PATH_FUNGUS_COST = 0x10, // Add penalty for each fungus tile for non-combat units without the Xenoempathy Dome.
    PATH_UNK_20 = 0x20, // Passed by Path_move for AI units but never used in Path_find.
    PATH_AVOID_ZOC = 0x40, // Penalty for enemy ZOC tiles without units. Cleared for sea and cloaked units.
    PATH_AVOID_TRT = 0x80, // Penalty for neutral owned tiles and for colony/former enemy tiles. Cleared for sea units.
    PATH_UNK_100 = 0x100, // Set by Path_move when remaining moves are at most move_rate_roads, never used in Path_find.
    PATH_OWNER_MODE = 0x200, // Owner mode: unit_id is owner_id, skip tiles owned by other factions.
    PATH_SKIP_UNOWNED = 0x400, // Owner mode only: skip tiles without an owner, otherwise they are passable.
    PATH_ALLOW_BORDER = 0x800, // Owner mode only: foreign tiles need diplomacy checks, otherwise they are skipped.
    PATH_UNK_1000 = 0x1000, // Set by Path_move when moves left are at most 2 (1 for Mind Worms), never used in Path_find.
};

void __cdecl Paths_atexit_dtor();
void __thiscall Path_init(Path* This);
void __thiscall Path_shutdown(Path* This);
void __thiscall Path_dtor(Path* This);
int __thiscall Path_zoc_path(Path* This, int x, int y, int faction_id);
int __thiscall Path_find(Path* This, int x1, int y1, int x2, int y2, int unit_id, int faction_id, int flags, int angle);
int __thiscall Path_move(Path* This, int veh_id, int faction_id);
void __thiscall Path_make_abstract(Path* This);
void __thiscall Path_merge(Path* This, int region_old, int region_new);
void __thiscall Path_territory(Path* This, int x, int y, int region, int faction_id);
void __thiscall Path_continent(Path* This, int x, int y, int region);
void __thiscall Path_continents(Path* This);
int __thiscall Path_sensors(Path* This, int faction_id, int* px, int* py);
void __cdecl reset_territory();
int __cdecl zoc_any(int x, int y, int faction_id);
int __cdecl zoc_veh(int x, int y, int faction_id);
int __cdecl zoc_sea(int x, int y, int faction_id);
int __cdecl zoc_move(int x, int y, int faction_id);
int __cdecl contiguous(int faction_id_1, int faction_id_2, int region, int flag);

