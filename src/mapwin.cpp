
#include "mapwin.h"

int* const dword_6874C4 = (int*)0x6874C4;

int __cdecl MapWin_right_menu_arty(int veh_id, int x, int y) {
    VEH* veh = &Vehs[veh_id];
    return map_range(veh->x, veh->y, x, y) <= arty_range(veh->unit_id);
}

/*
Render custom debug overlays with original and additional goals.
*/
void __thiscall MapWin_gen_overlays(Console* This, int x, int y) {
    Buffer* Canvas = &This->oMainWin.oCanvas;
    RECT rt;
    if (*GameState & STATE_OMNISCIENT_VIEW && This->DrawFlags & MAPWIN_DRAW_GOALS) {
        MapWin_tile_to_pixel(This, x, y, &rt.left, &rt.top);
        rt.right = rt.left + This->PixelsPerTileX;
        rt.bottom = rt.top + This->PixelsPerHalfTileY;

        char buf[20] = {};
        bool found = false;
        int color = 255;
        int value = mapdata[{x, y}].overlay;

        for (int faction = 1; faction < MaxPlayerNum && !found; faction++) {
            Faction& f = Factions[faction];
            MFaction& m = MFactions[faction];
            if (!f.base_count) {
                continue;
            }
            for (int i = 0; i < MaxGoalsNum && !found; i++) {
                Goal& goal = Factions[faction].goals[i];
                if (goal.x == x && goal.y == y && goal.priority > 0
                && goal.type != AI_GOAL_UNUSED ) {
                    found = true;
                    buf[0] = m.filename[0];
                    switch (goal.type) {
                        case AI_GOAL_ATTACK:
                            buf[1] = 'a';
                            color = ColorRed;
                            break;
                        case AI_GOAL_DEFEND:
                            buf[1] = 'd';
                            color = ColorYellow;
                            break;
                        case AI_GOAL_SCOUT:
                            buf[1] = 's';
                            color = ColorMagenta;
                            break;
                        case AI_GOAL_UNK_1:
                            buf[1] = 'n';
                            color = ColorBlue;
                            break;
                        case AI_GOAL_COLONIZE:
                            buf[1] = 'c';
                            color = ColorCyan;
                            break;
                        case AI_GOAL_TERRAFORM_LAND:
                            buf[1] = 'f';
                            color = ColorGreen;
                            break;
                        case AI_GOAL_UNK_4:
                            buf[1] = '^';
                            break;
                        case AI_GOAL_RAISE_LAND:
                            buf[1] = 'r';
                            break;
                        case AI_GOAL_NAVAL_BEACH:
                        case AI_GOAL_NAVAL_START:
                        case AI_GOAL_NAVAL_END:
                            buf[1] = 'n';
                            break;
                        default:
                            buf[1] = (goal.type < Thinker_Goal_ID_First ? '*' : 'g');
                            break;
                    }
                    snprintf(&buf[2], sizeof(buf) - 2, "%d", goal.priority);
                }
            }
        }
        if (!found && value != 0) {
            color = (value >= 0 ? ColorWhite : ColorYellow);
            snprintf(buf, sizeof(buf), "%d", value);
        }
        if (found || value) {
            Buffer_set_text_color(Canvas, color, 0, 1, 1);
            Buffer_set_font(Canvas, &This->oFont2, 0, 0, 0);
            Buffer_write_cent_l_7(Canvas, buf, &rt, 20);
        }
    }
}

void __thiscall MapWin_set_center(MapWindow* This, int x, int y, int flag) {
    // Fix visual issues where the game sometimes did not update the map properly
    // leaving blank areas visible when recentering it offscreen.
    if (conf.render_high_detail && !in_box(x, y, RenderTileBounds)) {
        This->DrawOnlyCursor = 0;
    }
    TutWin_reset(TutWin);
    int center_x = (x & ~1) + (y & 1);
    int old_tile_x = This->TileX;
    int old_tile_y = This->TileY;
    This->TileX = wrap(center_x);
    This->TileY = y;

    int dest_veh_id = -1;
    if (This == MapWin) {
        dest_veh_id = *dword_6874C4;
        if (dest_veh_id >= 0
        && (Vehs[dest_veh_id].faction_id == MapWin->cOwner || (*GameState & STATE_OMNISCIENT_VIEW))
        && !(*GameMorePreferences & MPREF_MAP_HIDE_ACTIVE_VEH_GOTO_PATH)) {
            GraphicWin_fill(&MapWin->oWinBuf, 9);
        }
    }
    if (old_tile_x != This->TileX || old_tile_y != This->TileY) {
        MapWin_draw_map(This, flag);
        if (!This->DrawToggleB) {
            WorldWin_follow_center(WorldWin, center_x, y);
        }
    }
    if (dest_veh_id >= 0) {
        draw_my_dest(dest_veh_id);
    }
}

int __thiscall MapWin_focus(MapWindow* This, int x, int y) {
    // Return value is non-zero when the map is recentered offscreen
    if (This != MapWin) {
        int result = 0;
        int tile_left = This->MapTileLeft;
        int tile_top = This->MapTileTop;
        int right = wrap(tile_left + 2 * This->TileDistEvenX - 2);
        int bottom = tile_top + 2 * This->TileDistEvenY - 2;
        int margin = (This->DrawFlags < 0 ? 4 : 2);
        int center_x = x;
        if (!map_is_flat()) {
            int dist_x = 2 * This->TileDistOddX;
            if (x <= dist_x && tile_left >= *MapAreaX - dist_x) {
                center_x = *MapAreaX + x;
            }
        }
        if (!This->MapPixelLeft) {
            if (map_is_flat()) {
                center_x = clamp(center_x, margin, *MapAreaX - margin - 1);
                center_x = (center_x & ~1) + (y & 1);
            }
            if (center_x <= margin + tile_left || center_x >= right - margin) {
                result = 1;
            }
        }
        if (!This->MapPixelTop) {
            y = clamp(y, margin, *MapAreaY - margin - 1);
            center_x = (center_x & ~1) + (y & 1);
            if (y <= margin + tile_top || y >= bottom - margin) {
                result = 1;
            }
        }
        if (!result) {
            return 0;
        }
        if (!This->DrawToggleB) {
            MapWin->field_23BFC = 1;
            MapWin->field_23BF8 = (MapWin->InVehMode == 0);
        }
        MapWin_set_center(This, center_x, y, 1);
        return result;
    }
    if (in_box(x, y, RenderTileBounds)) {
        return 0;
    }
    if (!This->DrawToggleB) {
        MapWin->field_23BFC = 1;
        MapWin->field_23BF8 = (MapWin->InVehMode == 0);
    }
    This->DrawOnlyCursor = 1;
    MapWin_set_center(This, x, y, 1);
    This->DrawOnlyCursor = 0;
    return 1;
}

