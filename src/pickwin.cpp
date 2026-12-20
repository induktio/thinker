#include "pickwin.h"

// PullDown entry limit is 64, one is consumed by RANDOM
static_assert(MaxPickFacNum >= 24 && MaxPickFacNum <= 63, "");

static char PickWinFilenames[64][24] = {};
static char PickWinFactions[64][24] = {};

static uint8_t* const SpriteTransColor = (uint8_t*)0x696D14;
static int* const PopupTextColorTitle = (int*)0x8C6C6C;

static void __cdecl pickwin_dblclick(int id) {
    if (id >= 1 && id <= 7) {
        PickWin_on_button_clicked(PickWin, id);
    }
}

static void pickwin_button_init(PickWindow* This, FlatButton* btn, const RECT* rc, int id, const char* text, bool upper) {
    strcpy_n(StrBuffer, StrBufLen, text);
    if (upper) {
        CharUpperA(StrBuffer);
    }
    BaseButton_init(btn, StrBuffer, id, rc->left, rc->top,
        rc->right - rc->left, rc->bottom - rc->top, This, 0);
    Buffer_set_font(&btn->oCanvas, &MainInfc->font1, NULL, NULL, NULL);
    CallFunc<62, FFlatButton>(btn);
    CallFunc<2, FFlatButton>(btn);
}

static void rebuild_faction_list(PickWindow* This, int selected_id) {
    ListBox_close(&This->listBox);
    Dialog_init_3(&This->listBox.dialog, &This->field_86AC, 0);
    This->listBox.border_width = 0;
    This->listBox.select_back_color = -1;
    This->listBox.dialog.field_B4 = 0;
    This->listBox.dialog.field_40 = 0;
    This->listBox.dialog.field_48 = 19;
    This->listBox.dialog.field_44 = 3;
    This->listBox.graphicWin.winflags = WIN_FL_CUSTOM_SCROLL;

    for (int i = 1; i < MaxPlayerNum; ++i) {
        if (This->pick_mode == 2 && !is_alive(i)) {
            continue;
        }
        if (!strcmp(MFactions[i].filename, "JENN282")) {
            strcpy_n(StrBuffer, StrBufLen, label_get(TL_Random));
        } else {
            snprintf(StrBuffer, StrBufLen, "%s|(%s)",
                MFactions[i].formal_name_faction, MFactions[i].desc_name_faction);
        }
        ListBox_item(&This->listBox, StrBuffer, i);
    }

    ListBox_attach(&This->listBox.dialog, This,
        This->listBox.dialog.ptWindow.x, This->listBox.dialog.ptWindow.y, 0x80020);
    ListBox_set_selected_id(&This->listBox, selected_id);
    This->listBox.cb_select_item = This->cb_pickwin;
    This->cb_pickwin(selected_id);
    CallFunc<62, FPickWin>(This);
}

void __thiscall PickWin_init(PickWindow* This, void(__cdecl *cb_func)(int), int pick_mode, int context_option) {
    Buffer buf;
    Buffer_ctor(&buf);
    auto guard = cleanup_handler([&] { Buffer_dtor(&buf); });

    This->context_option = context_option;
    This->cb_pickwin = cb_func;
    This->pick_mode = pick_mode;
    This->pick_button_id = 0;

    char (*filenames)[24] = (This == PickWin ? PickWinFilenames : This->filenames);
    char (*factionnames)[24] = (This == PickWin ? PickWinFactions : This->factionnames);
    int max_custom = (This == PickWin ? MaxPickFacNum : 24) - 14;

    if (text_open(alpha_file(), "FACTIONS")) {
        return;
    }
    for (int i = 0; i < 7; ++i) {
        text_get();
        strcpy_n(filenames[i], 24, text_item());
    }

    if (text_open(alpha_file(), "NEWFACTIONS")) {
        return;
    }
    for (int i = 7; i < 14; ++i) {
        text_get();
        strcpy_n(filenames[i], 24, text_item());
    }

    This->custom_faction_count = 0;
    if (text_open(alpha_file(), "CUSTOMFACTIONS")) {
        return;
    }
    text_get();
    while (*text_item()) {
        This->custom_faction_count++;
        text_get();
    }

    if (text_open(alpha_file(), "CUSTOMFACTIONS")) {
        return;
    }
    This->custom_faction_count = clamp(This->custom_faction_count, 0, max_custom);
    for (int i = 0; i < This->custom_faction_count; ++i) {
        text_get();
        strcpy_n(filenames[14 + i], 24, text_item());
    }

    int total_factions = 0;
    for (int i = 0; i < This->custom_faction_count + 14; ++i) {
        if (text_open(filenames[i], filenames[i])) {
            // Fix: when faction file cannot be opened, remove this entry from the list
            // instead of function return and freezing the user interface.
            continue;
        }
        text_get();
        text_item();
        text_item();
        strcpy_n(factionnames[total_factions], 24, text_item());
        if (total_factions != i) {
            strcpy_n(filenames[total_factions], 24, filenames[i]);
        }
        ++total_factions;
    }
    This->custom_faction_count = total_factions - 14;

    Buffer_load_pcx(&buf, "pickfac.pcx", NULL, 10, 236);
    This->sprite_w = 258;
    This->sprite_h = 90;
    This->sprite_y = 1;
    for (int i = 0; i < 3; ++i) {
        This->sprite_x = 1;
        RECT rc = {This->sprite_x, This->sprite_y, This->sprite_x + This->sprite_w, This->sprite_y + This->sprite_h};
        Sprite_extract(&This->sprites1[i], &buf, *SpriteTransColor, &rc, NULL);
        This->sprite_x += This->sprite_w + 1;
        SetRect(&rc, This->sprite_x, This->sprite_y, This->sprite_x + This->sprite_w, This->sprite_y + This->sprite_h);
        Sprite_extract(&This->sprites2[i], &buf, *SpriteTransColor, &rc, NULL);
        This->sprite_x += This->sprite_w + 1;
        SetRect(&rc, This->sprite_x, This->sprite_y, This->sprite_x + This->sprite_w, This->sprite_y + This->sprite_h);
        Sprite_extract(&This->sprites3[i], &buf, *SpriteTransColor, &rc, NULL);
        This->sprite_y += This->sprite_h + 1;
    }

    This->sprite_x = 1;
    This->sprite_w = 16;
    This->sprite_h = 16;
    This->sprite_y = 313;
    for (int i = 0; i < 3; ++i) {
        RECT rc = {This->sprite_x, This->sprite_y, This->sprite_x + This->sprite_w, This->sprite_y + This->sprite_h};
        Sprite_extract(&This->sprites4[i], &buf, *SpriteTransColor, &rc, NULL);
        This->sprite_y += This->sprite_h + 1;
    }
    Sprite_extract_2(&This->sprite5, &buf, *SpriteTransColor, This->sprite_x, This->sprite_y, 7, 13, NULL);

    This->sprite_x = 5;
    This->sprite_y = 5;
    This->sprite_w = 790;
    This->sprite_h = 300;
    GraphicWin_init(This, 5, 5, 790, 300, (char*)"", 0x1000000, NULL, NULL, NULL);
    Buffer_set_font(&This->oCanvas, &MainInfc->font1, NULL, NULL, NULL);
    Buffer_set_text_color(&This->oCanvas, PopupTextColorTitle[0], PopupTextColorTitle[1], 1, 1);

    SetRect(&This->rcBorder, 0, 0, This->sprite_w, This->sprite_h);
    This->rcPanel = This->rcBorder;
    InflateRect(&This->rcPanel, -4, -4);
    This->rcPanel.bottom = This->rcPanel.top + 30;

    This->sprite_x = This->rcPanel.left + 1;
    This->sprite_y = This->rcPanel.bottom + 4;
    This->sprite_h = 22;
    This->sprite_w = (This->rcPanel.right - This->rcPanel.left - 6) / 3;
    SetRect(&This->rcSpriteLeft, This->sprite_x, This->sprite_y,
        This->sprite_x + 258, This->sprite_y + 90);
    SetRect(&This->rcSpriteMiddle, This->rcSpriteLeft.right + 2, This->sprite_y,
        This->rcSpriteLeft.right + 260, This->sprite_y + 90);
    SetRect(&This->rcSpriteRight, This->rcSpriteMiddle.right + 2, This->sprite_y,
        This->rcSpriteMiddle.right + 260, This->sprite_y + 90);

    This->sprite_x = This->rcPanel.left + 345;
    int list_w = This->rcPanel.right - This->rcPanel.left - 350;
    SetRect(&This->field_86AC, This->rcPanel.left + 347, This->rcSpriteLeft.bottom + 3,
        This->rcPanel.left + 347 + list_w, This->rcSpriteLeft.bottom + 139);
    InflateRect(&This->field_86AC, -3, -3);
    OffsetRect(&This->field_86AC, -18, 0);
    for (int i = 0; i < 7; ++i) {
        int btn_y = This->field_86AC.top + i * 19;
        SetRect(&This->field_D638[i], This->field_86AC.right + 2, btn_y,
            This->field_86AC.right + 18, btn_y + 16);
    }

    This->sprite_x = This->rcPanel.left + 1;
    This->sprite_y = This->field_86AC.bottom + 7;
    This->sprite_w = (This->sprite_w * 3) / 4 - 1;
    SetRect(&This->field_9220, This->sprite_x, This->sprite_y,
        This->sprite_x + This->sprite_w, This->sprite_y + This->sprite_h);
    SetRect(&This->field_9210, This->field_9220.right + 2, This->sprite_y,
        This->field_9220.right + 2 + This->sprite_w, This->sprite_y + This->sprite_h);
    SetRect(&This->field_9260, This->field_9210.right + 2, This->sprite_y,
        This->field_9210.right + 2 + This->sprite_w, This->sprite_y + This->sprite_h);
    SetRect(&This->field_9230, This->field_9260.right + 2, This->sprite_y,
        This->field_9260.right + 2 + This->sprite_w, This->sprite_y + This->sprite_h);

    This->sprite_w = 216;
    This->sprite_x = This->rcPanel.left + 2;
    This->sprite_y = This->field_86AC.top - 2;
    SetRect(&This->field_9240, This->sprite_x, This->sprite_y,
        This->sprite_x + This->sprite_w, This->sprite_y + This->sprite_h);
    This->sprite_y += 25;
    SetRect(&This->field_9250, This->sprite_x, This->sprite_y,
        This->sprite_x + This->sprite_w, This->sprite_y + This->sprite_h);

    FlatButton* drop_btns[7] = {
        &This->flatButton10, &This->flatButton11, &This->flatButton12,
        &This->flatButton13, &This->flatButton14, &This->flatButton15,
        &This->flatButton16,
    };
    for (int i = 0; i < 7; ++i) {
        const RECT& rc = This->field_D638[i];
        BaseButton_init(drop_btns[i], NULL, i + 12345, rc.left, rc.top,
            rc.right - rc.left, rc.bottom - rc.top, This, 0);
        drop_btns[i]->spIconItem[0] = &This->sprites4[0];
        drop_btns[i]->spIconItem[1] = &This->sprites4[1];
        drop_btns[i]->spIconItem[2] = &This->sprites4[2];
        CallFunc<2, FFlatButton>(drop_btns[i]);
    }

    FlatButton* preset_btns[3] = {&This->flatButton1, &This->flatButton2, &This->flatButton3};
    const RECT* preset_rcs[3] = {&This->rcSpriteLeft, &This->rcSpriteMiddle, &This->rcSpriteRight};
    Sprite* preset_sprites[3] = {This->sprites1, This->sprites2, This->sprites3};
    const TextLabel preset_labels[3] = {TL_OriginalFactions, TL_NewFactions, TL_MixFactions};
    for (int i = 0; i < 3; ++i) {
        strcpy_n(StrBuffer, StrBufLen, label_get(preset_labels[i]));
        BaseButton_init(preset_btns[i], NULL, 0x100 + i, preset_rcs[i]->left, preset_rcs[i]->top,
            preset_rcs[i]->right - preset_rcs[i]->left, preset_rcs[i]->bottom - preset_rcs[i]->top, This, 0);
        preset_btns[i]->spIconItem[0] = &preset_sprites[i][0];
        preset_btns[i]->spIconItem[1] = &preset_sprites[i][1];
        preset_btns[i]->spIconItem[2] = &preset_sprites[i][2];
        BaseButton_set_bubble_text(preset_btns[i], StrBuffer);
        CallFunc<2, FFlatButton>(preset_btns[i]);
    }

    ListBox_close(&This->listBox);
    Dialog_init_3(&This->listBox.dialog, &This->field_86AC, 0);
    This->listBox.border_width = 0;
    This->listBox.select_back_color = -1;
    This->listBox.dialog.field_B4 = 0;
    This->listBox.dialog.field_40 = 0;
    This->listBox.dialog.field_48 = 19;
    This->listBox.dialog.field_44 = 3;
    This->listBox.graphicWin.winflags = WIN_FL_CUSTOM_SCROLL;
    This->listBox.dialog.dialog_flags &= ~4;
    This->listBox.field_40 = (int)pickwin_dblclick;

    pickwin_button_init(This, &This->flatButton4, &This->field_9210, 0x106, label_get(TL_ChangeName), false);
    pickwin_button_init(This, &This->flatButton5, &This->field_9220, 0x107,
        label_get(This->context_option ? TL_Quote : TL_Info), false);
    pickwin_button_init(This, &This->flatButton6, &This->field_9230, 0x103, label_get(TL_Cancel), true);
    pickwin_button_init(This, &This->flatButton9, &This->field_9260, 0x108, label_get(TL_OK), true);
    pickwin_button_init(This, &This->flatButton8, &This->field_9250, 0x105, label_get(TL_PlayRandomFaction), false);
    pickwin_button_init(This, &This->flatButton7, &This->field_9240, 0x104, label_get(TL_PlaySelectedFaction), false);

    ButtonGroup_init(&This->buttonGroup, 0, 0);
    ButtonGroup_add(&This->buttonGroup, &This->flatButton7);
    ButtonGroup_add(&This->buttonGroup, &This->flatButton8);
    ButtonGroup_set(&This->buttonGroup, 0x104, 1);
}

void __thiscall PickWin_on_button_clicked(PickWindow* This, int button_id) {
    char (*filenames)[24] = (This == PickWin ? PickWinFilenames : This->filenames);
    char (*factionnames)[24] = (This == PickWin ? PickWinFactions : This->factionnames);

    if (button_id >= 0x100 && button_id <= 0x102) {
        if (button_id == 0x100) {
            if (text_open(alpha_file(), "FACTIONS")) {
                return;
            }
        } else if (button_id == 0x101) {
            if (text_open(alpha_file(), "NEWFACTIONS")) {
                return;
            }
        }
        if (button_id != 0x102) {
            for (int i = 1; i < MaxPlayerNum; ++i) {
                text_get();
                strcpy_n(MFactions[i].filename, 24, text_item());
                strcpy_n(MFactions[i].search_key, 24, text_item());
            }
        }
        for (int i = 1; i < MaxPlayerNum; ++i) {
            if (button_id == 0x102) {
                strcpy_n(MFactions[i].filename, 24, "JENN282");
                strcpy_n(MFactions[i].search_key, 24, "JENN282");
            } else {
                read_faction2(i);
            }
        }
        int selected_id = (This->pick_mode & 2) ? MapWin->cOwner : DefaultPrefs->faction_id;
        rebuild_faction_list(This, selected_id);
        return;
    }
    if (button_id == 0x108) {
        if (This->buttonGroup.select_button_id == 0x105) {
            This->window_result = This->list_select_id;
            This->pick_button_id = 0x105;
        } else {
            This->window_result = Dialog_get_selected_id(&This->listBox.dialog);
            This->pick_button_id = 0;
        }
        CallFunc<58, FPickWin>(This);
        return;
    }
    if (button_id == 0x103) {
        This->window_result = -1;
        This->pick_button_id = 0;
        CallFunc<58, FPickWin>(This);
        return;
    }
    if (button_id <= 0 || button_id == 0x104 || button_id == 0x105) {
        return;
    }
    if (button_id < 8) {
        This->window_result = button_id;
        This->pick_button_id = 0;
        CallFunc<58, FPickWin>(This);
        return;
    }
    if (button_id < 12345) {
        This->window_result = Dialog_get_selected_id(&This->listBox.dialog);
        This->pick_button_id = button_id;
        CallFunc<58, FPickWin>(This);
        return;
    }

    int mouse_x = 0;
    int mouse_y = 0;
    Win_get_mouse_pos(This, &mouse_x, &mouse_y);
    Win_client_to_screen_2(This, &mouse_x, &mouse_y);

    PopMenu pop_menu;
    PopMenu_ctor(&pop_menu);
    auto guard = cleanup_handler([&] { PopMenu_dtor(&pop_menu); });

    PopMenu_init(&pop_menu);
    int total_factions = This->custom_faction_count + 14;
    for (int i = 0; i < total_factions; ++i) {
        Dialogs_item(&pop_menu.dialogs, factionnames[i], i);
    }
    strcpy_n(StrBuffer, StrBufLen, label_get(TL_Random));
    Dialogs_item(&pop_menu.dialogs, StrBuffer, total_factions);

    int choice = PopMenu_exec(&pop_menu, mouse_x, mouse_y, NULL);
    FlatButton* drop_btns[7] = {
        &This->flatButton10, &This->flatButton11, &This->flatButton12,
        &This->flatButton13, &This->flatButton14, &This->flatButton15,
        &This->flatButton16,
    };
    int current_id = button_id - 12345;
    if (current_id >= 0 && current_id < 7) {
        drop_btns[current_id]->hovered = 0;
        CallFunc<62, FFlatButton>(drop_btns[current_id]);
    }
    if (choice < 0 || choice > total_factions || current_id < 0 || current_id >= 7) {
        return;
    }
    int faction_id = current_id + 1;
    if (choice == total_factions) {
        strcpy_n(MFactions[faction_id].filename, 24, "JENN282");
        strcpy_n(MFactions[faction_id].search_key, 24, "JENN282");
    } else {
        strcpy_n(MFactions[faction_id].filename, 24, filenames[choice]);
        strcpy_n(MFactions[faction_id].search_key, 24, filenames[choice]);
        read_faction2(faction_id);
    }
    rebuild_faction_list(This, faction_id);
}
