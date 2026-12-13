#pragma once

#include "main.h"

int __cdecl MapWin_right_menu_arty(int veh_id, int x, int y);
void __thiscall MapWin_gen_overlays(Console* This, int x, int y);
void __thiscall MapWin_set_center(MapWindow* This, int x, int y, int flag);
int __thiscall MapWin_focus(MapWindow* This, int x, int y);


