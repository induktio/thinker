#pragma once

#include "main.h"

void __thiscall PickWin_init(PickWindow* This, void(__cdecl *cb_func)(int), int pick_mode, int context_option);
void __thiscall PickWin_on_button_clicked(PickWindow* This, int button_id);
