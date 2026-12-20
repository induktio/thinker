
SMACX Thinker Mod
=================

Thinker is a remake of game engine features for Alpha Centauri: Alien Crossfire.
By patching the game to use an additional DLL, many new features can be developed in C++.

* Visual changes to map rendering and random map generation
* Additional game mechanics and more detailed config options for the game rules
* Numerous previously fixed settings in the game engine can be adjusted from the config
* More options for resolution settings, movie playback and other user interface features
* Entirely rewritten production and movement AI with minor changes to diplomacy
* Improved automation routines are also available for player factions
* Includes [Scient's patches](Details.md)

This mod is tested to work with Good Old Games and Steam versions of Alpha Centauri Planetary Pack.
Note that official Alien Crossfire patch version 2.0 must be installed for the launcher to work with terranx.exe.
Older game version 1.0 is NOT supported by Thinker. Installing Scient's patch v2 also works since this terranx.exe can be used by the launcher.
Thinker also removes issues on Windows 11 update 24H2 and later that prevent playing the game expansion due to crashes after ending the turn.

[See more information](Details.md) about the features and recommended settings.
It's strongly recommended to read Details.md since many added features are not provided by the original game.
[Discuss here](https://github.com/induktio/thinker/discussions) about anything related to Thinker development.
Remember also to star and watch the repository to receive notifications about new updates.


Download
--------
These links are the only original source to download binary releases. See also the [Changelog](Changelog.md) for useful release notes.

* [Release versions](https://www.dropbox.com/sh/qsps5bhz8v020o9/AAAp6ioWxdo7vnG6Ity5W3o1a?dl=0&lst=)
* [Develop builds](https://www.dropbox.com/sh/qsps5bhz8v020o9/AADv-0D0-bPq22pgoAIcDRC3a/develop?dl=0&lst=)


Installation
------------
1. Extract the files to Alpha Centauri game folder. Changes to alphax.txt are optional.
2. Check Changelog.md and Details.md for useful information.
3. Change configuration from thinker.ini or just use the defaults.
4. Start the game from thinker.exe.
5. Press ALT+T to open Thinker's options menu. Another option is to check that mod version/build date is visible in the game version menu (CTRL+F4).
6. If neither of those options displays mod version, Thinker is incorrectly installed and not loaded.


Troubleshooting
---------------
The launcher requires original Alien Crossfire v2.0 terranx.exe in the same folder but this file is not modified on disk.
In case of startup problems, make sure the official v2.0 patch is applied to the game, and the mod is actually started
from the same folder with the game. Sometimes startup issues can be fixed by starting the launcher with administrator privileges.

Missing or blank dialog text after an update usually means that thinker.ini and modmenu.txt are from different versions.
Many dialog messages are redirected from script.txt to modmenu.txt as specified by script_label lines in thinker.ini.
These definitions are needed by the game and it should contain the same lines that are used by the current build.

Starting the game with screen scaling set to something other than 100% can clip part of the window off the screen.
Thinker attempts to set Windows DPI awareness for the game at startup. It is possible to restore the previous behavior by adding
DPIAware=0 to Alpha Centauri.ini. In that case setting scaling to 100% is still the workaround since the original game does not
have proper support for screen scaling. Sometimes opening/secret project video playback errors might be fixed by installing
[DDrawCompat](https://github.com/narzoul/DDrawCompat) but otherwise it is not necessary.

The current GOG Alpha Centauri Planetary Pack (13 November 2024) may not work on Windows XP by default. When starting the game
there can be an error message "The application failed to start because dwmapi.dll was not found." To fix this simply remove ddraw.dll
from the game folder. This file was added on the latest GOG version and it is not necessary to run the game on Windows XP.

Alt-tabbing may sometimes not work by default in Alpha Centauri's GOG version. To re-enable alt-tab feature, follow these steps.
First open a command prompt with administrator privileges in Alpha Centauri's installation folder. After entering the commands
below alt-tabbing should now work when the game is restarted.

    sdbinst -u game.sdb
    sdbinst -u game_add.sdb

After installing the game on Windows there might be a notification that Windows Features can't complete the requested changes.
This might be caused by a failure to install DirectPlay. First open a command prompt with administrator privileges.
Then after entering the command below DirectPlay should be automatically installed.

    dism /online /Enable-Feature /FeatureName:DirectPlay /All


Other mods
----------
* [SMAC-in-SMACX mod](Details.md#smac-in-smacx-mod) can be installed to play a game similar to original SMAC while Thinker is enabled.
* [Scient's patch](https://github.com/DrazharLn/scient-unofficial-smacx-patch) combines many fixes for the original game.
* [OpenSMACX](https://github.com/b-casey/OpenSMACX) has been a long-term project to recreate SMACX game engine.
* Also see [compatibility with other mods such as PRACX](Details.md#compatibility-with-other-mods).


Compiling
---------
For information on how to compile Thinker, see [Technical.md](Technical.md).


License
-------
This software is licensed under the MIT License. Check [License.md](License.md) for detailed conditions.

The original game assets are not covered by this license and remain property of Firaxis Games Inc and Electronic Arts Inc.

Sid Meier's Alpha Centauri and Sid Meier's Alien Crossfire is Copyright © 1997, 1998 by Firaxis Games Inc and Electronic Arts Inc.
