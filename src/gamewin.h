#pragma once

#include "main.h"

void __thiscall Console_new_base(Console* This, int veh_id);
void __thiscall Console_automate(Console* This, int veh_id, VehOrderAutoType mode);
void __thiscall Console_arty(Console* This, int veh_id);
void __thiscall Console_editor_fungus(Console* This);
void __thiscall Console_set_view(Console* This, int a2);
int __thiscall Console_veh_turn(Console* This);
void __thiscall Console_end_of_turn(Console* This);
void __thiscall Console_human_turn(Console* This);
void __thiscall Console_update_data(Console* This, int a2);
