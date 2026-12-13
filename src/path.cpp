
#include "path.h"

static uint32_t table_index(int x, int y) {
    return (x >> 1) + y * (*MapAreaX >> 1);
}

static int owner_bit(int owner) {
    if (conf.path_find_fix && owner < 0) {
        // Fix: avoid undefined behavior with negative count shifts when
        // unowned tiles have owner -1 which would become (1 << owner).
        return 0;
    }
    return 1 << owner;
}

void __cdecl Paths_atexit_dtor() {
    Path_shutdown(Paths);
}

void __thiscall Path_init(Path* This) {
    Path_shutdown(This);
    This->xDst = -1;
    This->yDst = -1;
    This->mapTable = (int32_t*)mem_get(4 * *MapAreaTiles);
    This->xTable = (int16_t*)mem_get(2 * *MapAreaTiles);
    This->yTable = (int16_t*)mem_get(2 * *MapAreaTiles);
    memset(This->mapTable, 0, 4 * *MapAreaTiles);
}

void __thiscall Path_shutdown(Path* This) {
    if (This->mapTable) {
        mem_free(This->mapTable);
    }
    if (This->xTable) {
        mem_free(This->xTable);
    }
    if (This->yTable) {
        mem_free(This->yTable);
    }
    This->mapTable = 0;
    This->yTable = 0;
    This->xTable = 0;
}

void __thiscall Path_dtor(Path* This) {
    Path_shutdown(This);
}

int __thiscall Path_zoc_path(Path*, int x, int y, int faction_id) {
    MAP* sq = mapsq(x, y);
    if (sq->base_who() >= 0) {
        return 0;
    }
    bool ocean = is_ocean(sq);
    for (int i = 0; i < 8; i++) {
        int nx = wrap(x + BaseOffsetX[i]);
        int ny = y + BaseOffsetY[i];
        MAP* adj = mapsq(nx, ny);
        if (!adj) {
            continue;
        }
        int owner = adj->veh_who();
        if (owner < 0 || owner == faction_id) {
            continue;
        }
        if (is_ocean(adj) == ocean
        && !(Factions[faction_id].diplo_status[owner] & (DIPLO_PACT|DIPLO_VENDETTA))) {
            if (!is_human(faction_id)) {
                return owner + 1;
            }
            for (int veh_id = veh_at(nx, ny); veh_id >= 0; veh_id = Vehs[veh_id].next_veh_id_stack) {
                if ((Vehs[veh_id].faction_id == faction_id && !Vehs[veh_id].is_invisible_lurker())
                || (Vehs[veh_id].visibility & (1 << faction_id))) {
                    return owner + 1;
                }
            }
        }
    }
    return 0;
}

int __thiscall Path_find(Path* This, int x1, int y1, int x2, int y2, int unit_id, int faction_id, int flags, int angle) {
    const int DefaultFindCost = 2000000000;
    int best_cost = DefaultFindCost;
    int owner_id = 0;
    int proto_id = unit_id;
    if (flags & PATH_OWNER_MODE) {
        owner_id = unit_id;
        proto_id = BSC_COLONY_POD;
    }
    int plan = Units[proto_id].plan;
    bool colony_former = (plan == PLAN_COLONY || plan == PLAN_TERRAFORM);
    bool is_sea = Units[proto_id].triad() == TRIAD_SEA;
    int toggle = (speed_proto(proto_id) == Rules->move_rate_roads);
    if (is_sea) {
        flags &= ~(PATH_AVOID_TRT|PATH_AVOID_ZOC);
    }
    if ((flags & PATH_AVOID_ZOC) && faction_id > 0 && proto_id >= 0 && has_abil(proto_id, ABL_CLOAKED)) {
        flags &= ~PATH_AVOID_ZOC;
    }
    int treaty_mask = 0;
    int truce_mask = 0;
    int vendetta_mask = 0;
    int own_mask = 0;
    int src_owner_mask = 0;
    int dst_owner_mask = 0;
    int dst_terr = 0;
    int zoc_here = 0; // Fix: always default initialize the variable

    auto vendetta_border = [&](int x, int y) -> int {
        for (int i = 0; i < 9; i++) {
            MAP* sq = mapsq(wrap(x + TableOffsetX[i]), y + TableOffsetY[i]);
            if (sq && (!i || (i & 1)) && (owner_bit(sq->owner) & vendetta_mask)) {
                return (i != 0) + 1;
            }
        }
        return 0;
    };
    auto vendetta_cost = [&](int x, int y, int own_terr) -> int {
        for (int i = 0; i < 9; i++) {
            MAP* sq = mapsq(wrap(x + TableOffsetX[i]), y + TableOffsetY[i]);
            if (!sq || !(owner_bit(sq->owner) & vendetta_mask)) {
                continue;
            }
            if (!i) {
                if (dst_terr != 1) {
                    return 2500;
                }
            } else if (i & 1) {
                if (!dst_terr && own_terr != 1) {
                    return 500;
                }
            } else {
                return (!own_terr && !dst_terr ? 100 : 0);
            }
        }
        return 0;
    };
    auto territory_cost = [&](MAP* sq, int x, int y) -> int {
        int owner_mask = owner_bit(sq->owner);
        if (owner_mask & own_mask) {
            return 0;
        }
        int cost = 0;
        if (owner_mask & treaty_mask) {
            cost = (*SunspotDuration <= 0 ? 1000 : 2500);
        } else if (owner_mask & truce_mask) {
            cost = (is_human(faction_id) ? 1 : 100);
        }
        if (cost) {
            if ((owner_mask & src_owner_mask) || (owner_mask & dst_owner_mask)) {
                cost = 1;
            }
            for (int i = 0; i < 21; i++) {
                MAP* adj = mapsq(wrap(x + TableOffsetX[i]), y + TableOffsetY[i]);
                if (adj && adj->base_who() > 0) {
                    cost *= 2;
                }
            }
        }
        return cost;
    };
    auto arty_cost = [&](int x, int y) -> int {
        int cost = 0;
        for (int i = 1; i < 25; i++) {
            int nx = wrap(x + TableOffsetX[i]);
            int ny = y + TableOffsetY[i];
            if (mapsq(nx, ny)) {
                for (int veh_id = veh_at(nx, ny); veh_id >= 0; veh_id = Vehs[veh_id].next_veh_id_stack) {
                    int owner = Vehs[veh_id].faction_id;
                    if (owner != faction_id && (Factions[faction_id].diplo_status[owner] & DIPLO_VENDETTA)
                    && can_arty(Vehs[veh_id].unit_id, 1)) {
                        cost += 100;
                    }
                }
            }
        }
        return cost;
    };

    if ((flags & PATH_AVOID_TRT) && faction_id > 0) {
        MAP* src_sq = mapsq(x1, y1);
        MAP* dst_sq = mapsq(x2, y2);
        src_owner_mask = owner_bit(src_sq->owner);
        dst_owner_mask = owner_bit(dst_sq->owner);
        for (int i = 1; i < MaxPlayerNum; i++) {
            if (faction_id == i) {
                continue;
            }
            uint32_t status = Factions[faction_id].diplo_status[i];
            if (!(status & DIPLO_TREATY) || (status & (DIPLO_SHALL_BETRAY|DIPLO_UNK_800))) {
                if (!(status & DIPLO_TRUCE) || (status & (DIPLO_SHALL_BETRAY|DIPLO_UNK_800))) {
                    if ((status & DIPLO_VENDETTA) && Factions[i].region_total_bases[dst_sq->region]) {
                        vendetta_mask |= 1 << i;
                    }
                } else {
                    truce_mask |= 1 << i;
                }
            } else if (!(status & DIPLO_PACT)) {
                treaty_mask |= 1 << i;
            }
        }
        own_mask = 1 << faction_id;
        if (colony_former) {
            dst_terr = vendetta_border(x2, y2);
        }
    }
    bool search = false;
    if (x2 != This->xDst || y2 != This->yDst || plan != Units[This->unit_id].plan
    || flags != This->field_20 || faction_id != This->faction_id2) {
        memset(This->mapTable, 0, 4 * *MapAreaTiles);
        This->field_20 = flags;
        This->xDst = x2;
        This->yDst = y2;
        This->unit_id = proto_id;
        This->faction_id2 = faction_id;
        search = true;
    } else if (!This->mapTable[table_index(x1, y1)]) {
        search = true;
    }
    if (search) {
        This->index2 = 0;
        This->index1 = 0;
        This->xTable[0] = x2;
        This->yTable[This->index1++] = y2;
        This->mapTable[table_index(x2, y2)] = 1;
        do {
            int cur_x = This->xTable[This->index2];
            int cur_y = This->yTable[This->index2];
            This->index2++;
            if (This->index2 == *MapAreaTiles) {
                This->index2 = 0;
            }
            if (*MultiplayerActive && (This->index2 & 0x3F) == 0) {
                do_all_non_input();
            }
            int cur_cost = This->mapTable[table_index(cur_x, cur_y)];
            if (cur_cost <= best_cost) {
                if (cur_x == x1 && cur_y == y1) {
                    best_cost = cur_cost;
                } else {
                    MAP* cur_sq = mapsq(cur_x, cur_y);
                    if ((flags & PATH_AVOID_ZOC) && faction_id > 0 && cur_cost > 1) {
                        zoc_here = (!is_ocean(cur_sq) ? Path_zoc_path(This, cur_x, cur_y, faction_id) : 0);
                    }
                    int cur_terr = 0;
                    if ((flags & PATH_AVOID_TRT) && faction_id > 0 && vendetta_mask && colony_former) {
                        cur_terr = vendetta_border(cur_x, cur_y);
                    }
                    for (int i = 0; i < 8; i++) {
                        int nx = wrap(cur_x + BaseOffsetX[i]);
                        int ny = cur_y + BaseOffsetY[i];
                        MAP* sq = mapsq(nx, ny);
                        if (!sq) {
                            continue;
                        }
                        bool ocean = is_ocean(sq);
                        if (ocean != is_sea && (nx != x1 || ny != y1) && (nx != x2 || ny != y2)) {
                            if (!is_sea) {
                                continue;
                            }
                            int base_owner = sq->base_who();
                            // Fix: added bounds checking for sea tiles without a base owner (-1) to avoid
                            // reading Factions[-1].diplo_status, it now counts as having no pact.
                            if (base_owner < 0 || (base_owner != faction_id
                            && !((!conf.path_find_fix || faction_id >= 0)
                            && (Factions[faction_id].diplo_status[base_owner] & DIPLO_PACT)))) {
                                continue;
                            }
                        }
                        if (plan == PLAN_ARTIFACT) {
                            if (goody_at(nx, ny)) {
                                continue;
                            }
                            if (faction_id >= 0) {
                                bool hidden = false;
                                for (int j = 0; j < 8; j++) {
                                    MAP* adj = mapsq(wrap(nx + BaseOffsetX[j]), ny + BaseOffsetY[j]);
                                    if (adj && !adj->is_known(faction_id)) {
                                        hidden = true;
                                        break;
                                    }
                                }
                                if (hidden) {
                                    continue;
                                }
                            }
                        }
                        if ((flags & PATH_ROADS_ONLY) && !(sq->items & BIT_ROAD) && sq->base_who() < 0) {
                            continue;
                        }
                        if ((flags & PATH_NO_FUNGUS) && sq->is_fungus()) {
                            continue;
                        }
                        int new_cost;
                        if (flags & PATH_STEP_COST) {
                            new_cost = cur_cost + 1;
                        } else {
                            int move_cost = mod_hex_cost(proto_id, faction_id, nx, ny, cur_x, cur_y, toggle);
                            if (flags & PATH_MIN_COST) {
                                move_cost = max(move_cost, Rules->move_rate_roads - 1);
                            }
                            new_cost = 16 * move_cost + cur_cost + 8;
                            if (sq->alt_level() > cur_sq->alt_level()) {
                                new_cost = 16 * move_cost + cur_cost + 7;
                            }
                            if (goody_at(nx, ny)) {
                                new_cost += Rules->move_rate_roads;
                            }
                        }
                        if ((flags & PATH_FUNGUS_COST) && sq->is_fungus()) {
                            new_cost += 6 * Rules->move_rate_roads;
                        }
                        if (faction_id >= 0) {
                            if (flags & PATH_OWNER_MODE) {
                                int owner = sq->owner;
                                if (faction_id != owner && owner_id != owner) {
                                    if (owner >= 0) {
                                        if (!(flags & PATH_ALLOW_BORDER)) {
                                            continue;
                                        }
                                        uint32_t status = Factions[faction_id].diplo_status[owner];
                                        if (!((!(status & DIPLO_UNK_100000) || (status & (DIPLO_PACT|DIPLO_VENDETTA)))
                                        && ((Factions[owner].diplo_status[faction_id] & (DIPLO_PACT|DIPLO_VENDETTA))
                                        || !is_human(owner)))) {
                                            continue;
                                        }
                                    } else if (flags & PATH_SKIP_UNOWNED) {
                                        continue;
                                    }
                                }
                            } else {
                                int veh_owner = sq->veh_who();
                                if (veh_owner >= 0 && veh_owner != faction_id
                                && !(Factions[faction_id].diplo_status[veh_owner] & DIPLO_PACT)) {
                                    continue;
                                }
                                if ((flags & PATH_AVOID_ZOC) && faction_id > 0 && veh_owner < 0) {
                                    if (zoc_here || map_range(nx, ny, x2, y2) > 1) {
                                        if (Path_zoc_path(This, nx, ny, faction_id)) {
                                            new_cost += 1000;
                                            if (zoc_here) {
                                                new_cost += 2000;
                                            }
                                        }
                                    }
                                }
                                if ((flags & PATH_AVOID_TRT) && faction_id > 0 && veh_owner < 0) {
                                    if (vendetta_mask && colony_former) {
                                        new_cost += vendetta_cost(nx, ny, cur_terr);
                                    }
                                    if (!is_human(faction_id) || sq->is_known(faction_id)) {
                                        new_cost += territory_cost(sq, nx, ny);
                                    }
                                    if (is_sea && ocean && sq->base_who() < 0) {
                                        // TODO unreachable code, sea units clear PATH_AVOID_TRT
                                        new_cost += arty_cost(nx, ny);
                                    }
                                }
                            }
                        }
                        if (new_cost < cur_cost + 1) {
                            new_cost = cur_cost + 1;
                        }
                        int32_t* slot = &This->mapTable[table_index(nx, ny)];
                        if (!*slot || *slot > new_cost) {
                            *slot = new_cost;
                            int j = This->index2;
                            while (j < This->index1 && !(This->xTable[j] == nx && This->yTable[j] == ny)) {
                                j++;
                            }
                            if (j == This->index1 && This->index1 < *MapAreaTiles) {
                                This->xTable[This->index1] = nx;
                                This->yTable[This->index1++] = ny;
                            }
                        }
                    }
                }
            }
        } while (This->index2 && This->index1 != This->index2);
        if (MapWinPtr[0]->DrawFlags & MAPWIN_UNK_4000) {
            MapWin_draw_map(MapWinPtr[0], 1);
        }
        if (best_cost == DefaultFindCost) {
            return -1;
        }
    }
    MAP* src_sq = mapsq(x1, y1);
    int best_score = DefaultFindCost;
    int best_dir = -1;
    if ((flags & PATH_AVOID_ZOC) && faction_id > 0) {
        zoc_here = (!is_ocean(src_sq) ? Path_zoc_path(This, x1, y1, faction_id) : 0);
    }
    int src_terr = 0;
    if ((flags & PATH_AVOID_TRT) && faction_id > 0 && vendetta_mask && colony_former) {
        src_terr = vendetta_border(x1, y1);
    }
    for (int i = 0; i < 8; i++) {
        int nx = wrap(x1 + BaseOffsetX[i]);
        int ny = y1 + BaseOffsetY[i];
        MAP* sq = mapsq(nx, ny);
        if (!sq) {
            continue;
        }
        if (nx == x2 && ny == y2) {
            return i;
        }
        int cost = This->mapTable[table_index(nx, ny)];
        if (!cost) {
            continue;
        }
        if (!(flags & PATH_STEP_COST)) {
            int move_cost = mod_hex_cost(proto_id, faction_id, x1, y1, nx, ny, toggle);
            if (flags & PATH_MIN_COST) {
                move_cost = max(move_cost, Rules->move_rate_roads - 1);
            }
            cost += 16 * move_cost;
            if (!is_sea && sq->alt_level() >= src_sq->alt_level()) {
                cost = clamp(cost - 1, 0, 999999);
            }
            if (goody_at(nx, ny)) {
                cost += Rules->move_rate_roads;
            }
        }
        if (faction_id >= 0 && !(flags & PATH_OWNER_MODE)) {
            int veh_owner = sq->veh_who();
            if (veh_owner >= 0 && veh_owner != faction_id
            && !(Factions[faction_id].diplo_status[veh_owner] & DIPLO_PACT)) {
                continue;
            }
            if ((flags & PATH_AVOID_ZOC) && faction_id > 0) {
                if (zoc_here || map_range(nx, ny, x2, y2) > 1) {
                    if (veh_owner < 0 && Path_zoc_path(This, nx, ny, faction_id)) {
                        cost += 1000;
                        if (zoc_here) {
                            cost += 2000;
                        }
                    }
                }
            }
            if ((flags & PATH_AVOID_TRT) && faction_id > 0) {
                if (vendetta_mask && colony_former) {
                    cost += vendetta_cost(nx, ny, src_terr);
                }
                if (!is_human(faction_id) || sq->is_known(faction_id)) {
                    cost += territory_cost(sq, nx, ny);
                }
                if (is_sea && is_ocean(sq) && sq->base_who() < 0) {
                    // TODO unreachable code, sea units clear PATH_AVOID_TRT
                    cost += arty_cost(nx, ny);
                }
            }
        }
        if (angle >= 0 && angle < 8 && i == (angle ^ 4)) {
            cost += 20 * Rules->move_rate_roads;
        }
        int score = (i & 1) + 2 * cost;
        if (score <= best_score) {
            best_score = score;
            best_dir = i;
        }
    }
    if (!conf.path_find_fix) {
        do_all_non_input();
    }
    return best_dir;
}

int __thiscall Path_move(Path* This, int veh_id, int faction_id) {
    VEH& veh = Vehs[veh_id];
    int flags = PATH_AVOID_TRT|PATH_AVOID_ZOC;
    int veh_faction_id = veh.faction_id;
    if (veh_faction_id != This->faction_id1) {
        This->xDst = -1;
        This->yDst = -1;
        This->faction_id1 = veh_faction_id;
    }
    int x1 = veh.x;
    int y1 = veh.y;
    int x2 = veh.waypoint_x[0];
    int y2 = veh.waypoint_y[0];
    if (!on_map(x2, y2)) {
        return -1;
    }
    if (x1 == x2 && y1 == y2) {
        return -1;
    }
    if (!is_human(veh_faction_id)
    && (veh.state & (VSTATE_UNK_20000|VSTATE_UNK_40000)) == (VSTATE_UNK_20000|VSTATE_UNK_40000)) {
        flags = PATH_AVOID_TRT|PATH_AVOID_ZOC|PATH_UNK_20;
    }
    if ((veh.state & (VSTATE_ON_ALERT|VSTATE_UNK_1000000)) == (VSTATE_ON_ALERT|VSTATE_UNK_1000000)) {
        flags &= ~PATH_AVOID_ZOC;
    } else {
        int moves_left = clamp(veh_speed(veh_id, 0) - veh.moves_spent, 0, 999);
        if (moves_left <= Rules->move_rate_roads) {
            flags |= PATH_UNK_100;
            if (moves_left <= (veh.unit_id != BSC_MIND_WORMS) + 1) {
                flags |= PATH_UNK_1000;
            }
        }
    }
    if (veh.offense_value() == 0 && !has_project(FAC_XENOEMPATHY_DOME, veh_faction_id)) {
        flags |= PATH_FUNGUS_COST;
    }
    if (veh.triad() != TRIAD_AIR) {
        if (map_range(x1, y1, x2, y2) != 0) {
            int rotate_angle = (veh.state & VSTATE_UNK_10000 ? veh.rotate_angle : -1);
            int result = Path_find(This, x1, y1, x2, y2, veh.unit_id, faction_id, flags, rotate_angle);
            if (result >= 0) {
                return result;
            }
            if ((veh.state & (VSTATE_ON_ALERT|VSTATE_UNK_1000000)) == (VSTATE_ON_ALERT|VSTATE_UNK_1000000)) {
                veh.order = ORDER_NONE;
                veh.state &= ~(VSTATE_ON_ALERT|VSTATE_UNK_1000000);
                return -1;
            }
        }
    }
    int zoc_here = zoc_move(x1, y1, veh_faction_id);
    int best_score = 99999;
    int best_dir = -1;
    for (int i = 0; i < 8; i++) {
        int nx = wrap(x1 + BaseOffsetX[i]);
        int ny = y1 + BaseOffsetY[i];
        MAP* sq = mapsq(nx, ny);
        if (!sq) {
            continue;
        }
        int dist = map_range(nx, ny, x2, y2);
        if (!dist) {
            return i;
        }
        int owner = sq->anything_at();
        if (owner < 0 || owner == veh_faction_id || (Factions[veh_faction_id].diplo_status[owner] & DIPLO_PACT)) {
            int triad = veh.triad();
            if (triad == TRIAD_AIR) {
                if (!(sq->items & BIT_AIRBASE)) {
                    int score = 32 * dist + vector_dist(nx, ny, x2, y2);
                    if (score < best_score) {
                        best_score = score;
                        best_dir = i;
                    }
                }
            } else if (is_ocean(sq) == (triad == TRIAD_SEA)) {
                // Fix: the original tested the map's first row instead of the tile being moved into
                MAP* base_sq = (conf.path_find_fix ? sq : &(*MapTiles)[nx >> 1]);
                if (!zoc_here || !zoc_move(nx, ny, veh_faction_id) || base_sq->base_who() == 0) {
                    int score = 32 * dist + mod_hex_cost(veh.unit_id, veh_faction_id, x1, y1, nx, ny, 0);
                    if (score < best_score) {
                        best_score = score;
                        best_dir = i;
                    }
                }
            }
        }
    }
    if (best_dir < 0) {
        veh.order = ORDER_NONE;
        if (!is_human(veh_faction_id)) {
            veh_skip(veh_id);
        }
    }
    if (!(veh.state & VSTATE_UNK_10000) || best_dir != (veh.rotate_angle ^ 4)
    || veh.triad() == TRIAD_AIR) {
        return best_dir;
    }
    veh.state &= ~VSTATE_UNK_10000;
    veh.order = ORDER_NONE;
    if (!is_human(veh_faction_id)) {
        veh_skip(veh_id);
    }
    return -1;
}

void __thiscall Path_make_abstract(Path*) {
    for (int y = 0; y < *MapAbstractY; y++) {
        for (int x = y & 1; x < *MapAbstractX; x += 2) {
            uint8_t region = 0;
            for (int i = 0; i < 9; i++) {
                MAP* sq = mapsq(wrap(5 * x + TableOffsetX[i]), 5 * y + TableOffsetY[i]);
                if (sq && !is_ocean(sq)) {
                    region = sq->region;
                    break;
                }
            }
            abstract_set(x, y, region);
        }
    }
}

void __thiscall Path_merge(Path*, int region_old, int region_new) {
    Continents[region_new].tile_count += Continents[region_old].tile_count;
    Continents[region_old].tile_count = 0;
    for (int i = 0; i < *MapAreaTiles; i++) {
        MAP* sq = &(*MapTiles)[i];
        if (sq->region == region_old) {
            sq->region = region_new;
        }
    }
}

void __thiscall Path_territory(Path* This, int x, int y, int /*region*/, int faction_id) {
    if (!is_ocean(mapsq(x, y))) {
        This->index2 = 0;
        This->index1 = 0;
        This->xTable[0] = x;
        This->yTable[This->index1++] = y;
        do {
            int cur_x = This->xTable[This->index2];
            int cur_y = This->yTable[This->index2];
            This->index2++;
            for (int i = 0; i < 8; i++) {
                int nx = wrap(cur_x + BaseOffsetX[i]);
                int ny = cur_y + BaseOffsetY[i];
                MAP* sq = mapsq(nx, ny);
                if (sq && cur_y && cur_y != *MapAreaY - 1) {
                    if (!is_ocean(sq) && !sq->unk_1 && sq->owner == faction_id) {
                        sq->unk_1 = 1;
                        This->xTable[This->index1] = nx;
                        This->yTable[This->index1++] = ny;
                    }
                }
            }
        } while (This->index2 && This->index1 != This->index2);
        if (!conf.path_find_fix) {
            do_all_non_input();
        }
    }
}

void __thiscall Path_continent(Path* This, int x, int y, int region) {
    Continents[region].tile_count = 0;
    int fresh_count = 0;
    This->index2 = 0;
    This->index1 = 0;
    This->xTable[0] = x;
    This->yTable[This->index1++] = y;
    region_set(x, y, region);
    bool ocean = is_ocean(mapsq(x, y));
    do {
        int cur_x = This->xTable[This->index2];
        int cur_y = This->yTable[This->index2];
        This->index2++;
        Continents[region].tile_count++;
        for (int i = 0; i < 8; i++) {
            int nx = wrap(cur_x + BaseOffsetX[i]);
            int ny = cur_y + BaseOffsetY[i];
            MAP* sq = mapsq(nx, ny);
            if (sq && cur_y && cur_y != *MapAreaY - 1) {
                if (is_ocean(sq) == ocean && !sq->region) {
                    if (ocean && (sq->landmarks & LM_FRESH)) {
                        fresh_count++;
                    }
                    region_set(nx, ny, region);
                    This->xTable[This->index1] = nx;
                    This->yTable[This->index1] = ny;
                    This->index1++;
                }
            }
        }
    } while (This->index2 && This->index1 != This->index2);
    if (fresh_count) {
        int is_fresh = (fresh_count >= 3 * Continents[region].tile_count / 4);
        for (int j = 0; j < *MapAreaY; j++) {
            for (int i = j & 1; i < *MapAreaX; i += 2) {
                if (mapsq(i, j)->region == region) {
                    bit2_set(i, j, LM_FRESH, is_fresh);
                }
            }
        }
    }
    do_all_non_input();
}

void __thiscall Path_continents(Path* This) {
    int land_region = 0;
    int ocean_region = 64;
    for (int i = 0; i < *MapAreaTiles; i++) {
        (*MapTiles)[i].region = 0;
    }
    if (conf.path_find_fix) {
        // Fix: reset counts since polar or unused regions can otherwise have incorrect values
        for (int i = 0; i < 128; i++) {
            Continents[i].tile_count = 0;
        }
    }
    for (int y = 1; y < *MapAreaY - 1; y++) {
        for (int x = y & 1; x < *MapAreaX; x += 2) {
            MAP* sq = mapsq(x, y);
            if (!sq || sq->region != 0) {
                continue;
            }
            int first_region;
            int last_region;
            int region;
            if (!is_ocean(sq)) {
                first_region = 0;
                last_region = 62;
                region = clamp(++land_region, 0, 62);
            } else {
                first_region = 64;
                last_region = 126;
                region = clamp(++ocean_region, 64, 126);
            }
            Path_continent(This, x, y, region);
            if (region == last_region) {
                int smallest = -1;
                int tile_count = Continents[region].tile_count;
                for (int i = first_region; i < last_region; i++) {
                    if (Continents[i].tile_count < tile_count) {
                        tile_count = Continents[i].tile_count;
                        smallest = i;
                    }
                }
                if (smallest < 0) {
                    Path_merge(This, region, last_region + 1);
                } else {
                    Path_merge(This, smallest, last_region + 1);
                    Path_merge(This, region, smallest);
                }
            }
        }
    }
    for (int x = 0; x < *MapAreaX; x += 2) {
        int region = (!is_ocean(mapsq(x, 0)) ? 63 : 127);
        region_set(x, 0, region);
        Continents[region].tile_count++;
    }
    int last_y = *MapAreaY - 1;
    for (int x = last_y & 1; x < *MapAreaX; x += 2) {
        int region = (!is_ocean(mapsq(x, last_y)) ? 63 : 127);
        region_set(x, last_y, region);
        Continents[region].tile_count++;
    }
    int largest = 0;
    int total = 0;
    for (int i = 1; i < 63; i++) {
        total += Continents[i].tile_count;
        if (Continents[i].tile_count > largest) {
            largest = Continents[i].tile_count;
        }
    }
    if (largest < 4 * total / 5) {
        *GameState &= ~STATE_UNK_100;
    } else {
        *GameState |= STATE_UNK_100;
    }
    for (int i = 0; i < 64; i++) {
        memset(Continents[i].sea_coasts, 0, sizeof(Continents[i].sea_coasts));
    }
    for (int y = 0; y < *MapAreaY; y++) {
        for (int x = y & 1; x < *MapAreaX; x += 2) {
            MAP* sq = mapsq(x, y);
            int region;
            if (!sq || (region = sq->region) >= 64) {
                continue;
            }
            for (int i = 0; i < 8; i++) {
                MAP* nsq = mapsq(wrap(x + BaseOffsetX[i]), y + BaseOffsetY[i]);
                if (nsq && nsq->region >= 64) {
                    uint32_t offset;
                    uint32_t mask;
                    bitmask(nsq->region - 64, &offset, &mask);
                    Continents[region].sea_coasts[offset] |= mask;
                    i += 2 - (i & 1);
                }
            }
        }
    }
    Path_make_abstract(This);
    do_all_non_input();
}

int __thiscall Path_sensors(Path* This, int faction_id, int* px, int* py) {
    int result = 1;
    memset(This->mapTable, 0, 4 * *MapAreaTiles);
    This->xDst = -1;
    This->yDst = -1;
    int src_x = *px;
    int src_y = *py;
    int best_score = 9999;
    int region = mapsq(src_x, src_y)->region;
    for (int y = 0; y < *MapAreaY; y++) {
        for (int x = y & 1; x < *MapAreaX; x += 2) {
            MAP* sq = mapsq(x, y);
            if (!sq || sq->region != region || whose_territory(faction_id, x, y, 0, 0) != faction_id) {
                continue;
            }
            if (sq->base_who() >= 0) {
                continue;
            }
            int veh_owner = sq->veh_who();
            if (veh_owner >= 0 && veh_owner != faction_id
            && !(Factions[faction_id].diplo_status[veh_owner] & DIPLO_PACT)) {
                continue;
            }
            int zoc = zoc_veh(x, y, faction_id);
            // Fix: zoc_veh returns faction id + 1 but the original used it directly to index diplo_status
            int zoc_owner = (conf.path_find_fix ? zoc - 1 : zoc);
            if (zoc == 1 || (zoc && (Factions[faction_id].diplo_status[zoc_owner] & DIPLO_VENDETTA))) {
                continue;
            }
            if (sq->items & (BIT_MINE|BIT_SOLAR|BIT_MONOLITH|BIT_CONDENSER|BIT_THERMAL_BORE)) {
                continue;
            }
            if (bonus_at(x, y)) {
                continue;
            }
            if (((sq->val3 & 0xC0) <= TILE_ROLLING && sq->is_rainy_or_moist() && !sq->is_fungus())
            || (sq->is_fungus() && !has_tech(Rules->tech_preq_improv_fungus, faction_id))) {
                continue;
            }
            int flags = 0;
            for (int i = 0; i < 25; i++) {
                int nx = wrap(x + TableOffsetX[i]);
                int ny = y + TableOffsetY[i];
                if (!mapsq(nx, ny)) {
                    continue;
                }
                if ((is_sensor(nx, ny) && whose_territory(faction_id, nx, ny, 0, 0) == faction_id)
                || This->mapTable[table_index(nx, ny)]) {
                    if (i < 9) {
                        flags |= 1;
                    }
                    flags |= 2;
                }
            }
            if (flags & 1) {
                continue;
            }
            int score = vector_dist(src_x, src_y, x, y);
            for (int i = 0; i < 25; i++) {
                int nx = wrap(x + TableOffsetX[i]);
                int ny = y + TableOffsetY[i];
                MAP* adj = mapsq(nx, ny);
                if (adj && adj->base_who() == faction_id) {
                    flags |= 4;
                    bool covered = false;
                    for (int j = 0; j < 25; j++) {
                        int ux = wrap(nx + TableOffsetX[j]);
                        int uy = ny + TableOffsetY[j];
                        if (mapsq(ux, uy)
                        && (is_sensor(ux, uy) || This->mapTable[table_index(ux, uy)])
                        && whose_territory(faction_id, ux, uy, 0, 0) == faction_id) {
                            covered = true;
                            break;
                        }
                    }
                    if (!covered) {
                        flags |= 8;
                    }
                }
            }
            if (!(flags & 4)) {
                score += 400;
            }
            if (!(flags & 8)) {
                score += 800;
            }
            if (!(flags & 2) || (flags & 8)) {
                This->mapTable[table_index(x, y)] = score + 1;
            } else {
                score += 200;
            }
            if (score < best_score) {
                best_score = score;
                *px = x;
                *py = y;
                result = 0;
            }
        }
    }
    do_all_non_input();
    return result;
}

void __cdecl reset_territory() {
    for (int i = 0; i < MaxPlayerNum; i++) {
        for (int j = 0; j < 128; j++) {
            Factions[i].region_territory_tiles[j] = 0;
            Factions[i].region_visible_tiles[j] = 0;
            Factions[i].region_good_tiles[j] = 0;
            Factions[i].region_unk_5[j] = 0;
            Factions[i].region_unk_6[j] = 0;
            Factions[i].region_territory_pods[j] = 0;
        }
    }
    for (int i = 0; i < 128; i++) {
        Continents[i].pods = 0;
        Continents[i].world_site = 0;
    }
    for (int y = 0; y < *MapAreaY; y++) {
        for (int x = y & 1; x < *MapAreaX; x += 2) {
            MAP* sq = mapsq(x, y);
            int region = sq->region;
            for (int i = 1; i < MaxPlayerNum; i++) {
                if (Factions[i].player_flags & PFLAG_STRAT_SEARCH_OBJECTIVES) {
                    if (sq->items & BIT_SUPPLY_REMOVE) {
                        Factions[i].region_visible_tiles[region]++;
                    }
                } else if ((Factions[i].player_flags & PFLAG_MAP_REVEALED) || (sq->visibility & (1 << i))) {
                    Factions[i].region_visible_tiles[region]++;
                }
            }
            int faction_id = -1;
            int base_id = base_find_3(x, y, -1, region, -1, -1);
            if (base_id >= 0) {
                int max_dist = Rules->territory_max_dist_base;
                if (is_ocean(sq)) {
                    max_dist >>= 1;
                }
                if (*BaseFindDist < max_dist) {
                    faction_id = (uint8_t)Bases[base_id].faction_id;
                }
            }
            if (is_ocean(sq)) {
                for (int i = 0; i < 9; i++) {
                    int nx = wrap(x + TableOffsetX[i]);
                    int ny = y + TableOffsetY[i];
                    if (mapsq(nx, ny)) {
                        int adj_base_id = base_at(nx, ny);
                        if (adj_base_id >= 0) {
                            faction_id = (uint8_t)Bases[adj_base_id].faction_id;
                            break;
                        }
                    }
                }
            }
            if (faction_id != sq->owner) {
                sq->landmarks |= LM_UNK_400000;
                *GameDrawState |= 1;
            }
            sq->owner = faction_id;
            if (faction_id < 0) {
                faction_id = 0;
            }
            Factions[faction_id].region_territory_tiles[region]++;
            if (sq->is_rainy_or_moist() && (sq->val3 & 0xC0) < TILE_ROCKY && !(sq->items & BIT_FUNGUS)) {
                Factions[faction_id].region_good_tiles[region]++;
                if (sq->is_base_radius()) {
                    Factions[faction_id].region_unk_5[region]++;
                }
            }
            int site_value = 0;
            if (!sq->is_base_radius()) {
                site_value = sq->val2 >> 4;
                if (!site_value) {
                    site_value = world_site(x, y, 0);
                    site_set(x, y, site_value);
                }
            }
            Continents[region].world_site = max(Continents[region].world_site, site_value);
            if (faction_id && site_value > Factions[faction_id].region_unk_6[region]) {
                Factions[faction_id].region_unk_6[region] = site_value;
            }
            if (goody_at(x, y)) {
                Continents[region].pods++;
                Factions[faction_id].region_territory_pods[region]++;
                if (faction_id) {
                    if ((sq->visibility & (1 << faction_id))
                    || (!is_human(faction_id) && *DiffLevel > DIFF_LIBRARIAN)) {
                        add_site(faction_id, 3, 1, x, y);
                    }
                } else {
                    for (int i = 1; i < MaxPlayerNum; i++) {
                        if (Factions[i].region_total_bases[region]
                        && ((sq->visibility & (1 << i)) || (!is_human(i) && *DiffLevel > DIFF_LIBRARIAN))
                        && !at_site(i, 3, x, y)
                        && base_find_3(x, y, i, region, -1, -1) >= 0
                        && *BaseFindDist >= Rules->territory_max_dist_base
                        && *BaseFindDist <= 2 * Rules->territory_max_dist_base) {
                            add_site(i, 3, 1, x, y);
                        }
                    }
                }
            }
        }
    }
}

/*
If zone of control exists on the tile, these functions return faction id + 1.
Otherwise return value is 0 (however seems to be treated as boolean).
*/
int __cdecl zoc_any(int x, int y, int faction_id) {
    for (const auto& p : NearbyTiles) {
        int x2 = wrap(x + p[0]);
        int y2 = y + p[1];
        MAP* sq = mapsq(x2, y2);
        if (sq) {
            int owner = sq->anything_at();
            if (owner >= 0 && owner != faction_id && !has_pact(faction_id, owner)) {
                return owner + 1;
            }
        }
    }
    return 0;
}

int __cdecl zoc_veh(int x, int y, int faction_id) {
    int value = 0;
    for (const auto& p : NearbyTiles) {
        int x2 = wrap(x + p[0]);
        int y2 = y + p[1];
        MAP* sq = mapsq(x2, y2);
        if (sq) {
            int owner = sq->veh_who();
            if (owner >= 0 && owner != faction_id && !has_pact(faction_id, owner)) {
                owner++;
                if (value <= owner) {
                    value = owner;
                }
            }
        }
    }
    return value;
}

int __cdecl zoc_sea(int x, int y, int faction_id) {
    bool sea_tile = is_ocean(mapsq(x, y));
    for (const auto& p : NearbyTiles) {
        int x2 = wrap(x + p[0]);
        int y2 = y + p[1];
        MAP* sq = mapsq(x2, y2);
        if (sq) {
            int owner = sq->veh_who();
            if (owner >= 0 && owner != faction_id && is_ocean(sq) == sea_tile
            && !has_pact(faction_id, owner)) {
                for (int k = veh_at(x2, y2); k >= 0; k = Vehs[k].next_veh_id_stack) {
                    if (Vehs[k].faction_id != faction_id
                    && (Vehs[k].visibility & (1 << faction_id)
                    || (!*MultiplayerActive && !(Vehs[k].flags & VFLAG_INVISIBLE)))) {
                        return owner + 1;
                    }
                }
            }
        }
    }
    return 0;
}

int __cdecl zoc_move(int x, int y, int faction_id) {
    MAP* sq = mapsq(x, y);
    if (sq && !sq->is_base()) {
        return zoc_sea(x, y, faction_id);
    }
    return 0;
}

int __cdecl contiguous(int faction_id_1, int faction_id_2, int region, int flag) {
    if (region && (!Factions[faction_id_1].region_total_bases[region]
    || !Factions[faction_id_2].region_total_bases[region])) {
        return 0;
    }
    for (int i = 0; i < *MapAreaTiles; i++) {
        (*MapTiles)[i].unk_1 = 0;
    }
    for (int i = 0; i < *BaseCount; i++) {
        if (Bases[i].faction_id != faction_id_1) {
            continue;
        }
        MAP* sq1 = mapsq(Bases[i].x, Bases[i].y);
        int base_region = sq1->region;
        if ((region && base_region != region) || sq1->unk_1) {
            continue;
        }
        Path_territory(Paths, Bases[i].x, Bases[i].y, base_region, faction_id_1);
        for (int j = 0; j < *BaseCount; j++) {
            if (Bases[j].faction_id != faction_id_2) {
                continue;
            }
            MAP* sq2 = mapsq(Bases[j].x, Bases[j].y);
            if (sq2->region != base_region || sq2->unk_1) {
                continue;
            }
            Path_territory(Paths, Bases[j].x, Bases[j].y, base_region, faction_id_2);
            int path_flag = (flag ? PATH_ALLOW_BORDER|PATH_SKIP_UNOWNED : 0) | PATH_OWNER_MODE | PATH_STEP_COST;
            if (Path_find(Paths, Bases[i].x, Bases[i].y, Bases[j].x, Bases[j].y,
            faction_id_1, faction_id_2, path_flag, -1) >= 0) {
                return 1;
            }
        }
    }
    return 0;
}
