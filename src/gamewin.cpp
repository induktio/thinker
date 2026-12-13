
#include "gamewin.h"

int* const dword_685478 = (int*)0x685478;
int* const dword_68547C = (int*)0x68547C;
int* const dword_8CC248 = (int*)0x8CC248;
int* const dword_90D930 = (int*)0x90D930;
int* const dword_93F664 = (int*)0x93F664;


void __thiscall Console_new_base(Console* This, int veh_id) {
    int x = Vehs[veh_id].x;
    int y = Vehs[veh_id].y;
    int faction_id = Vehs[veh_id].faction_id;

    if (!Vehs[veh_id].is_colony()) {
        NetMsg_pop(NetMsg, "NEEDCOLONISTS", 5000, 0, 0);
        return;
    }
    int base_id = base_at(x, y);
    MAP* sq = mapsq(x, y);

    if (is_ocean(sq) != (Vehs[veh_id].triad() == TRIAD_SEA) && base_id < 0) {
        NetMsg_pop(NetMsg, "NOTINTRIAD", 5000, 0, 0);
        return;
    }
    if (sq->is_fungus() && base_id < 0) {
        NetMsg_pop(NetMsg, "FUNGUSDANGUS", 5000, 0, 0);
        return;
    }
    if (sq->items & BIT_MONOLITH) {
        NetMsg_pop(NetMsg, "NOTONMONOLITH", 5000, 0, 0);
        return;
    }
    if (sq->is_rocky() && base_id < 0) {
        NetMsg_pop(NetMsg, "NOTONROCKY", 5000, 0, 0);
        return;
    }
    if (not_my_turn()) {
        NetMsg_pop(NetMsg, "SIMULNO", 5000, 0, 0);
        return;
    }
    if (!veh_ready(veh_id)) {
        NetMsg_pop(NetMsg, "UNITMOVED", 5000, 0, 0);
        return;
    }
    if (base_id < 0) {
        for (int i = 0; i < 8; i++) {
            MAP* adjacent = mapsq(wrap(x + BaseOffsetX[i]), y + BaseOffsetY[i]);
            if (adjacent && adjacent->base_who() >= 0) {
                NetMsg_pop(NetMsg, "BASETOONEAR", 5000, 0, 0);
                return;
            }
        }
        int owner_id = whose_territory(faction_id, x, y, 0, 0);

        if (Factions[faction_id].base_count && owner_id >= 0 && owner_id != faction_id
        && !(Factions[faction_id].diplo_status[owner_id] & DIPLO_VENDETTA)) {
            parse_says(0, get_title(faction_id), -1, -1);
            parse_says(1, get_pact_hood(faction_id, owner_id), -1, -1);
            parse_says(2, get_noun(owner_id), -1, -1);
            parse_says(3, get_adjective(owner_id), -1, -1);
            parse_says(5, get_title(owner_id), -1, -1);
            parse_says(6, get_name(owner_id), -1, -1);
            uint32_t status = Factions[faction_id].diplo_status[owner_id];

            if (status & DIPLO_PACT) {
                NetMsg_pop(NetMsg, is_ocean(sq) ? "TERRPACT2" : "TERRPACT", 5000, 0, 0);
                return;
            }
            if ((status & DIPLO_TREATY) || *MultiplayerActive) {
                const char* label;
                if (status & DIPLO_TREATY) {
                    label = is_ocean(sq) ? "TERRTREATY2" : "TERRTREATY";
                } else {
                    label = is_ocean(sq) ? "TERRTRUCE2" : "TERRTRUCE";
                }
                if (!X_pop(label, 0)) {
                    return;
                }
            } else {
                *DiploCaptionOff = 8;
                wants_to_speak(faction_id, owner_id);
                parse_says(0, get_adjective(owner_id), -1, -1);
                parse_says(1, get_title(faction_id), -1, -1);
                parse_says(2, get_name(faction_id), -1, -1);
                parse_says(3, MFactions[faction_id].adj_insult_faction, -1, -1);

                if (!X_pops(is_ocean(sq) ? "THISLANDISMYLAND2" : "THISLANDISMYLAND",
                FactionPortraits[owner_id], 0)) {
                    diplomacy_ends(faction_id, owner_id);
                    return;
                }
                parse_says(0, get_title(faction_id), -1, -1);
                parse_says(1, get_name(faction_id), -1, -1);
                parse_says(2, MFactions[faction_id].adj_insult_faction, -1, -1);
                parse_says(3, get_adjective_leader(faction_id), -1, -1);
                parse_says(4, get_phrase(owner_id, 13), -1, -1);
                parse_says(5, get_noun_phrase(faction_id, 10), -1, -1);
                snprintf(StrBuffer, StrBufLen, "BULLY%d", game_random(0, 7));
                X_pops(StrBuffer, FactionPortraits[owner_id], 0);
                diplomacy_ends(faction_id, owner_id);
            }
        }
        int content_pop;
        int base_limit;
        psych_check(faction_id, &content_pop, &base_limit);
        int base_count = Factions[faction_id].base_count;

        if (base_count && !(base_count % base_limit)) {
            parse_num(0, base_limit);
            if (popp(ScriptFile, base_count != base_limit ? "BUREAUCRACY2" : "BUREAUCRACY",
            POPUP_BTN_CANCEL, "bureau_sm.pcx", 0) < 0) {
                return;
            }
        }
    }
    char base_name[StrBufLen] = {};
    mod_name_base(faction_id, base_name, 0, is_ocean(sq));

    auto redraw_map = []() {
        if (*GamePreferences & PREF_MAP_SHOW_BASE_GRID) {
            draw_map(1);
        }
    };
    if (base_id < 0) {
        *dword_685478 = x;
        *dword_68547C = y;
        redraw_map();
        int choice = X_pop_ask("NEWBASE", 23, base_name, 0, 0);
        *dword_68547C = -99;
        *dword_685478 = -99;
        if (choice) {
            redraw_map();
            return;
        }
        strcpy_n(base_name, sizeof(base_name), ParseStrBuffer[0].str);
    }
    ambience(209);

    if (not_my_turn()) {
        NetMsg_pop(NetMsg, "SIMULNO", 5000, 0, 0);
        redraw_map();
        return;
    }
    if (NetDaemon_lock_veh(NetState, &veh_id, 4, -1, -1, 0)) {
        redraw_map();
        return;
    }
    const char* error = nullptr;

    if (!Vehs[veh_id].is_colony()) {
        error = "NEEDCOLONISTS";
    } else if (base_id < 0 && is_ocean(sq) != (Vehs[veh_id].triad() == TRIAD_SEA)) {
        error = "NOTINTRIAD";
    } else if (base_id < 0 && sq->is_fungus()) {
        error = "FUNGUSDANGUS";
    } else if (sq->items & BIT_MONOLITH) {
        error = "NOTONMONOLITH";
    } else if (!veh_ready(veh_id)) {
        error = "UNITMOVED";
    }
    if (error) {
        NetDaemon_unlock_veh(NetState);
        NetMsg_pop(NetMsg, error, 5000, 0, 0);
        redraw_map();
        return;
    }
    int existing_base_id = base_at(x, y);

    if (existing_base_id >= 0) {
        ++Bases[existing_base_id].pop_size;
        synch_base(existing_base_id);
        if (*MultiplayerActive) {
            message_veh(0x2407, veh_id, 0, 0);
        } else {
            kill(veh_id);
        }
        BaseWin_check_base(BaseWin, existing_base_id);
        NetDaemon_await_exec(NetState, 1);
        return;
    }
    for (int i = 0; i < 8; i++) {
        MAP* adjacent = mapsq(wrap(x + BaseOffsetX[i]), y + BaseOffsetY[i]);
        if (adjacent && adjacent->base_who() >= 0) {
            NetDaemon_unlock_veh(NetState);
            NetMsg_pop(NetMsg, "BASETOONEAR", 5000, 0, 0);
            redraw_map();
            return;
        }
    }
    int new_base_id;

    if (*MultiplayerActive) {
        log_say("Sending BUILD BASE message", base_name, veh_id, faction_id, 0);
        message_base(0x2408, veh_id, base_name, 0);
        NetDaemon_await_exec(NetState, 1);
        new_base_id = base_at(x, y);
    } else {
        log_say_2("Manually building base", 0, 0, 0);
        new_base_id = action_build(veh_id, base_name);
    }
    // Fix: move check to cover cases even during multiplayer if action_build may fail
    if (new_base_id < 0) {
        return;
    }
    if (Console_ready_search(This, -1) < 0) {
        *GameState |= STATE_UNK_4;
    }
    parse_says(0, Bases[new_base_id].name, -1, -1);
    parse_num(0, *CurrentMissionYear);

    if (*MultiplayerActive) {
        NetMsg_pop(NetMsg, "BASEFOUNDED", 5000, 0, 0);
    } else {
        const char* land_pcx = (MFactions[faction_id].rule_flags & RFLAG_ALIEN)
            ? "al_col_sm.pcx" : "colfoun_sm.pcx";
        popp(ScriptFile, "BASEFOUNDED", 0, is_ocean(sq) ? "seabas_sm.pcx" : land_pcx, 0);
        BaseWin_zoom(BaseWin, new_base_id, 1);
    }
    Console_update_data(MapWin, 1);
}

void __thiscall Console_automate(Console*, int veh_id, VehOrderAutoType mode) {
    debug("Console_automate %d %d\n", veh_id, mode);
    if (veh_id < 0 || veh_id >= *VehCount) {
        return;
    }
    VEH& veh = Vehs[veh_id];
    UNIT& unit = Units[veh.unit_id];
    bool check = mode != ORDERA_BOMBING_RUN;
    if (unit.plan == PLAN_TERRAFORM) {
        if (mode == ORDERA_TERRA_AUTO_MAGTUBE || mode == ORDERA_TERRA_AUTO_ROAD) {
            if (unit.triad() != TRIAD_LAND || is_ocean(veh.x, veh.y)) {
                return;
            }
        }
        if (mode == ORDERA_TERRA_AUTO_MAGTUBE) {
            if (!has_tech(Terraform[FORMER_MAGTUBE].preq_tech, veh.faction_id)) {
                return;
            }
            check = true;
        } else if (mode == ORDERA_TERRA_FARM_MINE_ROAD || mode == ORDERA_TERRA_FARM_SOLAR_ROAD) {
            MAP* sq = mapsq(veh.x, veh.y);
            if (!sq || sq->base_who() >= 0) {
                return;
            }
        }
    }
    if (check) {
        if (!NetDaemon_lock_veh(NetState, &veh_id, 0, -1, -1, 0)) {
            if (mode == ORDERA_ON_ALERT) {
                veh.waypoint_x[1] = veh.x;
                veh.waypoint_y[1] = veh.y;
                if (unit.range() != 0) {
                    action_home(veh_id, 0);
                    if (veh.order == ORDER_MOVE_TO) {
                        veh.waypoint_x[1] = veh.waypoint_x[0];
                        veh.waypoint_y[1] = veh.waypoint_y[0];
                    }
                    veh.order = ORDER_NONE;
                }
            }
            veh.order_auto_type = mode;
            veh.order = ORDER_NONE;
            veh.state = (veh.state & ~(VSTATE_UNK_2000000|VSTATE_UNK_1000000)) | VSTATE_ON_ALERT;
            veh.waypoint_count = 0;
            synch_veh(veh_id);
            NetDaemon_await_synch(NetState);
            NetDaemon_unlock_veh(NetState);
        }
    } else {
        if (unit.triad() == TRIAD_AIR && unit.offense_value() != 0) {
            veh.order = ORDER_NONE;
            Console_cursor_on_2(MapWin, 11, -1);
        }
    }
}

void __thiscall Console_arty(Console*, int veh_id) {
    VEH* veh = &Vehs[veh_id];
    if (!can_arty(veh->unit_id, 1)) {
        return;
    }
    if (not_my_turn()) {
        NetMsg_pop(NetMsg, "SIMULNO", 5000, 0, 0);
    } else if (!veh_ready(veh_id)) {
        NetMsg_pop(NetMsg, "UNITMOVED", 5000, 0, 0);
    } else {
        MAP* sq = mapsq(veh->x, veh->y);
        if (!is_ocean(sq) || veh->triad() == TRIAD_SEA || sq->base_who() >= 0) {
            Console_cursor_on_2(MapWin, 10, arty_range(Vehs[veh_id].unit_id));
            MapWindow* map_win = MapWinPtr[0];
            Win* win = (Win*)((char*)map_win + ((int*)map_win->vtable)[1]);
            int mouse_x;
            int mouse_y;
            Win_get_mouse_pos(win, &mouse_x, &mouse_y);
            CallFunc<17, FMapWin_on_mouse_move>((MapWindow*)win, mouse_x, mouse_y);
        } else {
            NetMsg_pop(NetMsg, "SEAARTY", 5000, 0, 0);
        }
    }
}

/*
Fix potential crash when a game is loaded after using Edit Map > Generate/Remove Fungus > No Fungus.
Original version changed MapWin->cOwner variable for unknown reason which is skipped.
*/
void __thiscall Console_editor_fungus(Console*) {
    auto_undo();
    int v1 = X_pop_6("FUNGOSITY", POPUP_BTN_CANCEL, 0);
    if (v1 >= 0) {
        int v2 = 0;
        if (!v1 || (v2 = X_pop_6("FUNGMOTIZE", POPUP_BTN_CANCEL, 0)) > 0) {
            MAP* sq = *MapTiles;
            for (int i = 0; i < *MapAreaTiles; ++i, ++sq) {
                sq->items &= ~BIT_FUNGUS;
                for (int j = 1; j < 8; ++j) {
                    sq->visible_items[j - 1] = sq->items;
                }
            }
        }
        if (v2 < 0) {
            return;
        }
        if (v1 > 0) {
            int v3 = *MapNativeLifeForms;
            *MapNativeLifeForms = v1 - 1;
            world_fungus();
            *MapNativeLifeForms = v3;
        }
        draw_map(1);
    }
}

static void wait_loop_tutorial() {
    wait_loop();
    if (*dword_8CC248) {
        *dword_8CC248 = 0;
        TutWin_tour(TutWin);
    }
}

void __thiscall Console_set_view(Console* This, int a2) {
    if (MapWin->InVehMode || a2) {
        ambience(30);
        This->InVehMode = 0;
        This->field_23BF8 = 1;
        This->field_23BFC = 1;
        if (This->MapNeedsRedraw) {
            This->MapNeedsRedraw = 0;
            MapWin_draw_map(MapWinPtr[0], 1);
        }
        draw_cursor();
        Console_update_data(This, 0);
        MainMenu_check(&This->oMainMenu, This->VehID);
    }
}

int __thiscall Console_veh_turn(Console* This) {
    This->field_23BE4 = 1;
    int waited = 0;
    int entered = 0;
    int skip_count = 0;

    if ((*GamePreferences & PREF_BSC_TUTORIAL_MSGS) && !Vehs[This->VehID].order) {
        Console_give_hints(This);
    }
    int was_ready = veh_ready(This->VehID);

    while (((veh_selectable(This->VehID) && veh_ready(This->VehID) == was_ready
    && (was_ready || !Vehs[This->VehID].order)) || !MapWin->InVehMode)
    && (This->field_23BE4 || This->field_23BF0 == 2)
    && This->field_23BE8
    && !*ControlTurnA
    && !end_of_game(0)
    && (!*MultiplayerActive || !(*GameState & STATE_UNK_800))) {
        entered = 1;
        if (This->field_23BF0 == 2) {
            This->field_23BF0 = 0;
            This->field_23BE4 = Vehs[This->VehID].order == ORDER_MOVE_TO;
        }
        if (NetState->dword_93E8E0) {
            if (MapWin->InVehMode) {
                Console_set_view(This, 1);
            } else {
                waited = 1;
                wait_loop();
            }
        } else {
            if (This->field_23D24) {
                if (Vehs[This->VehID].order == ORDER_NONE
                && !(Vehs[This->VehID].state & (VSTATE_EXPLORE|VSTATE_ON_ALERT))) {
                    This->field_23D24 = 0;
                    This->VehID = -1;
                    break;
                }
            }
            bool wait_for_input = false;
            if (!MapWin->InVehMode) {
                wait_for_input = true;
            } else if (!veh_ready(This->VehID)) {
                if (Vehs[This->VehID].order != ORDER_NONE
                || (Vehs[This->VehID].state & (VSTATE_EXPLORE|VSTATE_ON_ALERT))) {
                    This->VehID = -1;
                    break;
                }
                wait_for_input = true;
            } else if (Win_is_visible(BaseWin) || Win_is_visible(ReportWin)) {
                wait_for_input = true;
            } else if (Vehs[This->VehID].state & (VSTATE_EXPLORE|VSTATE_ON_ALERT)) {
                if (NetDaemon_automated_lock(NetState, &This->VehID, 4)) {
                    break;
                }
                ++*dword_93F664;
                if (++skip_count <= 20) {
                    if (mod_enemy_veh(This->VehID)) {
                        if (*MultiplayerActive) {
                            NetDaemon_unlock_veh(NetState);
                            This->VehID = -1;
                        }
                        --*dword_93F664;
                        break;
                    }
                    --*dword_93F664;
                } else {
                    veh_skip(This->VehID);
                    if (*MultiplayerActive) {
                        synch_veh(This->VehID);
                        NetDaemon_await_synch(NetState);
                        NetDaemon_unlock_veh(NetState);
                    }
                    --*dword_93F664;
                }
            } else {
                uint8_t order = Vehs[This->VehID].order;
                if (!order) {
                    skip_count = 0;
                } else if (++skip_count > (order != ORDER_MOVE_TO ? 20 : 100)) {
                    if (order == ORDER_MOVE_TO) {
                        Vehs[This->VehID].order = ORDER_NONE;
                    } else {
                        veh_skip(This->VehID);
                    }
                    if (*MultiplayerActive) {
                        synch_veh(This->VehID);
                        NetDaemon_await_synch(NetState);
                        NetDaemon_unlock_veh(NetState);
                    }
                    continue;
                }
                if (!NetDaemon_action(NetState, This->VehID, 0)) {
                    Vehs[This->VehID].state |= VSTATE_WORKING;
                    wait_for_input = true;
                }
            }
            if (wait_for_input) {
                waited = 1;
                wait_loop_tutorial();
            }
        }
    }
    This->field_23BE4 = 0;
    if (!entered) {
        This->VehID = -1;
    }
    return waited;
}

void __thiscall Console_end_of_turn(Console* This) {
    This->field_23BE4 = 1;
    int veh_count = *VehCount;

    while (!MapWin->InVehMode) {
        if (!This->field_23BE4 || !This->field_23BE8 || *ControlTurnA || end_of_game(0)
        || veh_count != *VehCount || (*MultiplayerActive && (*GameState & STATE_UNK_800))) {
            break;
        }
        wait_loop_tutorial();
    }
    This->field_23BE4 = 0;
}

void __thiscall Console_human_turn(Console* This) {
    int waited = 0;
    int last_veh_count = -1;

    *dword_90D930 = 0;
    WorldWin_set_world_map(WorldWin);
    *GameState &= ~STATE_UNK_400;
    *dword_93A940 = 1;
    This->field_23D1C = 0;

    for (int i = 0; i < *VehCount; i++) {
        Vehs[i].state &= ~VSTATE_UNK_8000000;
    }
    if (*ControlTurnMove) {
        if (MapWin->InVehMode) {
            Console_set_move(This, 1);
        } else {
            Console_set_view(This, 1);
        }
    } else {
        This->VehID = -1;
        Console_set_move(This, 0);
    }
    MainMenu_check(&This->oMainMenu, This->VehID);
    StatusWin_reset(StatusWin);
    InfoWin_reset(InfoWin);
    This->field_23BE8 = 1;
    This->field_23D24 = 0;

    if (*ControlTurnMove) {
        if (This->VehID < 0 || !veh_ready(This->VehID)
        || (Vehs[This->VehID].state & (VSTATE_EXPLORE|VSTATE_ON_ALERT))
        || Vehs[This->VehID].order != ORDER_NONE) {
            Console_set_view(This, 0);
        }
    }
    if (*MultiplayerActive) {
        FX_play(Sounds, 33);
    }
    *ControlTurnMove = 0;

    do {
        if ((*GameState & STATE_VICTORY_CONQUER) && !(*GameState & STATE_GAME_DONE)
        && (*GameRules & RULES_VICTORY_CONQUEST)) {
            parse_says(0, get_title(MapWin->cOwner), -1, -1);
            parse_says(1, get_name(MapWin->cOwner), -1, -1);
            parse_says(2, get_noun(MapWin->cOwner), -1, -1);
            X_pop("CONQUERPLANET", 0);
            *GameState |= STATE_GAME_DONE;
        }
        int veh_id = This->VehID;
        bool veh_valid = veh_id >= 0 && *VehCount == last_veh_count
            && (This->field_23BEC ? veh_selectable(veh_id) : veh_ready(veh_id));

        if (!veh_valid) {
            Console_ready(This);
        } else if (MapWin->InVehMode && !This->field_23BF4) {
            int x = Vehs[veh_id].x;
            int y = Vehs[veh_id].y;
            This->field_23BF8 = 0;
            if (This->MapNeedsRedraw) {
                This->MapNeedsRedraw = 0;
                MapWin_draw_map(MapWinPtr[0], 1);
            }
            MapWin_draw_cursor(MapWinPtr[0]);
            Console_cursor_next(This, x, y);
            if (!This->field_23BF0 || Vehs[This->VehID].order != ORDER_MOVE_TO) {
                VEH* veh = &Vehs[This->VehID];
                Console_focus(This, veh->x, veh->y, veh->faction_id);
                Console_update_data(This, 0);
                MainMenu_check(&This->oMainMenu, This->VehID);
            }
        }
        last_veh_count = *VehCount;
        This->field_23BF4 = 0;
        This->field_23BF0 = 0;
        This->field_23BEC = 0;

        if (This->VehID < 0) {
            *GameState |= STATE_UNK_2;
            if (Win_is_visible(BaseWin) || Win_is_visible(ReportWin)) {
                *GameState |= STATE_UNK_4;
            }
            This->field_23BE8 = 1;
            if (!Console_edit_lock(This)) {
                bool pause_end_turn = (*GamePreferences & PREF_BSC_PAUSE_END_TURN) != 0;
                if (pause_end_turn || *MultiplayerActive || *PbemActive || !waited
                || (*GameState & STATE_UNK_4)) {
                    if (!pause_end_turn || *MultiplayerActive) {
                        parse_num(0, game_year(*CurrentTurn));
                        NetMsg_pop(NetMsg, waited ? "ENDOFTURN" : "ENDOFTURN1", 5000, 0, 0);
                    }
                } else {
                    This->field_23BE8 = 0;
                }
            }
            if (!This->field_23BE8) {
                break;
            }
            Console_set_view(This, 1);
            Console_focus(This, MapWin->CursorListX[MapWin->CursorListIndex],
                MapWin->CursorListY[MapWin->CursorListIndex], This->cOwner);
        }
        Console_turn_hints(This);
        *GameState &= ~STATE_UNK_4;

        if (This->VehID < 0) {
            Effect* effect = &Sounds->effects[57];
            if (!CallFunc<23, FWave>(effect)) {
                CallFunc<35, FWave>(effect);
                CallFunc<56, FWave_set_reverb_mix>(effect, 0.0f);
                CallFunc<7, FWave>(effect);
            }
            ambience(203);
            Console_end_of_turn(This);
        } else {
            *GameState &= ~STATE_UNK_2;
            waited |= Console_veh_turn(This);
        }
        if (*ControlTurnA) {
            return;
        }
        if (*GameState & STATE_UNK_4) {
            waited = 0;
        }
        if (This->field_23BF8) {
            draw_cursor();
        }
    } while (This->field_23BE8 && !*ControlTurnA
    && (!*MultiplayerActive || !(*GameState & STATE_UNK_800)) && !end_of_game(0));

    ambience(30);
    flush_input();
    This->field_23BE8 = 0;
    go_reset();
}

void __thiscall Console_update_data(Console*, int a2) {
    InfoWin_change(InfoWin, a2);
    StatusWin_redraw(StatusWin);
    MapWin_main_caption(MapWinPtr[0]);
}

