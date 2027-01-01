# Project Unknown (new VISE menu)

A new menu for GTA VI 1.0.2.1 (larp-more-better 0.9.x). It is built as a VISE
plugin (`.asi`) and uses the ViceHook ABI that VISE supports. It is not a copy
of Kerosene. It takes the idea of a category list, toggles, choices and actions,
and uses its own code and layout.

- Menu key: **F2**
- Colors: dark grey and red
- Data folder: `plugins\Project Unknown\` (settings, logo, `menu.log`)


## Credits
- VISE (letilav0) - https://github.com/letilav0/VISE
- ViceHook (0x000NULL) - https://github.com/0x000NULL/vicehook
- Larp More Better - https://github.com/larp-more-better/larp-more-better
- Kerosene (ACDevkit) - https://github.com/ACDevkit/Kerosene
- Real Car Logos (robin00795) - https://github.com/robin00795/gta6-real-car-logos
- Third-party notices bundled with ViceHook: `sdk/vicehook/NOTICE.md`


## Real Car Logos compatibility
Project Unknown checks for the Real Car Logos mod by robin00795 in the game
`mods` folder (`mods\carswap.dll` and the `mods\carswap` folder). The
`noms_*.carpatch` name patches are not required. If it is installed, the
Vehicle > SPAWN Car list and spawn status use the real
vehicle names from that mod. If it is not installed, the normal game names
stay in place. The result is written to `menu.log` (lines starting with
`real_car_logos:`). GitHub: https://github.com/robin00795/gta6-real-car-logos

## Build

Run `build.bat`. It writes `build\ProjectUnknown.asi`. It needs the ViceHook
SDK in `sdk\vicehook` (copied from the old project) and MSVC.

## Install for VISE

VISE loads its `xinput1_4.dll` proxy from the folder with `larp.exe`. In
larp-more-better 0.9.x that is the game folder, not `bin\`.

Use VISE 1.2.1 or later (tested with VISE 1.2.2). The money options call VISE's own natives
`VISE::_ADD_CASH` and `VISE::_BANK_DEBIT` (added in VISE 1.2.0).

1. Copy these files from `bin\` of the VISE install into the game folder
   (beside `larp.exe`): `xinput1_4.dll`, `vise_core.dll`, `ViceHook.dll`,
   `vise.ini`, and the `profiles`, `plugins`, `scripts` folders.
2. In `vise.ini`, set `enable_overlay = true` under `[vise]`.
3. Copy `build\ProjectUnknown.asi` into `plugins\`.
4. Copy `Project Unknown\` (logo and settings folder) into `plugins\`.
5. Remove `ViceHook.dll` and other `.asi` menus from `mods\` so two hooks do
   not run.

## Features (0.1)

- Player: God Mode, Never Wanted, Infinite Ammo, Heal Player, Clear Wanted
- Vehicle: Vehicle God Mode, Repair Vehicle, Boost Forward, Spawn Vehicle
- World: Weather, Time, Freeze Time, Slow Motion
- Move: Teleport to Waypoint, Move Up 3 m
- System: Reset All Toggles

The menu has two pages: the category list first, then the items of the
selected category. Keys: Up/Down or W/S select, Enter opens a category or uses
an item, Left/Right or A/D change a value, Backspace goes back, Esc or F2
closes. Gamepad (Xbox and PS5): LB/L1 + RB/R1 opens or closes the menu, d-pad
or left stick navigates, A (cross) uses, B (circle) goes back or closes.
While the menu is open, the game does not get keyboard, pad or mouse input.
In Vehicle, Spawn Vehicle spawns the shown car with Enter/A, and Spawn in
Vehicle puts you in the car. PlayStation pads (DualSense / DualShock 4) are
read directly through HID when VISE has no pad state.

Player options: God Mode, Never Wanted, Police Ignore You, Lock Wanted Level,
Wanted Level, Infinite Ammo, No Ragdoll, No Vehicle Ejection, Unlimited
Stamina, Fast Health Regen, Invisible, Freeze Player, Heal Player, Armour
Vest, Clear Wanted. Vehicle options: Vehicle God Mode, Auto Repair, Always
Clean, Repair Vehicle, Boost Forward, Stop Vehicle, Vehicle Jump, Flip Upright,
Fix Tyres, Spawn in Vehicle, Spawn Vehicle. World: Weather, Time, Freeze Time,
Slow Motion, Lightning Strike. Move: Teleport to Waypoint, Move Up. There is a
CREDITS page at the bottom of the category list. Spawner debug lines go to
`menu.log`.

Native ids come from VISE's `1.0.2.1` native map. Call shapes follow VISE's
helper scripts for this game build.

## Version 0.4 (Player and vehicle batch)
- Player: Noclip (WASD, Space/E up, Ctrl/Q down, Shift fast, Alt slow), Run Speed (1x-5x), Super Jump with Jump Height choice, Everyone Ignores You.
- Vehicle: Engine Power, Top Speed, Brake Power (hold S while driving forward), Vehicle Jump Height choice, Delete Vehicle.
- All new settings are saved in `settings.ini`.

## Version 0.5 (fixes and next batch)
- Fixed CREDITS row position on the category page.
- Added a GameInput pad filter: while the menu is open the game gets no face buttons, shoulders, d-pad, sticks or triggers from a PlayStation pad.
- Vehicle: Grip choice (Stock to 500%), Police Siren toggle.
- Move: Move Forward 6 m.

## Version 0.6 (handling tuner)
- CREDITS page: selectable GitHub links. Select a name and press Enter / A to open it in the browser. Link text is bigger and fits the panel.
- Vehicle handling uses ViceHook handling functions: Grip (real tyre grip), Brake Force, Vehicle Mass, Speed Cap, Steering.

## Version 0.7 (bigger UI and vehicle extras part 1)
- Menu is about 12% bigger. "by whos_jono" is bigger.
- CREDITS page: Up/Down now moves between the two links; Enter / A opens the link.
- Vehicle: Paint Primary and Paint Secondary colors, Unlimited Nitrous toggle, Remove Tracker action.
- Player: Add $50,000 action.

## Version 0.8 (menu settings, themes, animations)
- Paint Primary now paints slots 1, 2 and 3; Paint Secondary paints slots 2 and 3.
- New MENU tab: Move Up/Down/Left/Right, Reset Position, Menu Size (Small, Medium, Large, X Large), Theme (Red, Blue, Green, Purple, Orange, Cyan, Gold). Saved in settings.ini.
- Smooth scroll and sliding selection highlight animations.

## Version 0.9 (Craze font, sub-pages, next batch)
- Menu text and logo use the Craze font (`plugins\Project Unknown\craze.ttf`). The logo color follows the menu theme.
- Working animations: selection highlight slides, list scrolls smoothly, pages slide in, menu slides in on open.
- PLAYER is split into pages: Main, Wanted, Movement.
- VEHICLE is split into pages: Main, Handling, Style, Fuel & Keys, Drive.
- Vehicle > Fuel & Keys: Refuel, Infinite Fuel, Unlock (No Key).
- Vehicle > Drive: Auto Drive to Waypoint, Cruise Around, Stop Auto Drive, Speedometer (shows speed on screen).
- New settings saved in settings.ini: infinite_fuel, speedo.
- CREDITS: added Pian45 Studio (Craze font) with link to https://www.1001fonts.com/craze-font.html.

## Version 0.9.1 (Valty menu font, scroll fix, next batch)
- Menu text uses Valty Demo font (`plugins\Project Unknown\valty.otf`). The logo stays in Craze.
- CREDITS: added Pandeka Foundry (Valty font) with link to https://www.1001fonts.com/valty-demo-font.html.
- Fixed list scrolling: the highlight and rows move together, so scrolling is smooth and does not bounce.
- Player > Main: Unlimited Focus toggle, Refill Focus action.
- World: Gravity choice, Traffic Density choice, Pedestrians choice.
- Move: Save Current Position, Go to Saved Position (saved in settings.ini).
- Vehicle > Drive: Speed Units choice (KM/H, MPH, M/S).

## Version 0.9.2 (background design, scroll fix, next batch)
- Menu background: black-hole picture (`plugins\Project Unknown\blackhole.png`) blended over the dark grey panel and slightly translucent. Theme-colored glow runs around the inside edge of the panel.
- Scrolling now uses one smooth follow speed for rows and highlight, so it does not bounce.
- CREDITS: fixed Pandeka Foundry (Valty font) row and link.
- Player > Movement: Jump Forward (45 deg) and Explosive Landing toggles for Super Jump.
- Vehicle > Drive: Auto Drive Speed choice (60, 90, 120, 160 km/h).

## Version 0.9.3 (new menu background from user image)
- Background is now the ornate frame picture (`plugins\Project Unknown\background.png`), resized to the menu box (628x1000).
- Menu content is inset so the selections sit inside the frame. Theme glow runs along the inside edge of the frame.
- The picture is drawn at 90% opacity with a dark blend so it matches the menu grey and is slightly see-through.

## Version 0.9.4 (frame fit, footer icons, smooth scroll)
- Layout now follows the inner opening of the ornate frame (x 52..576, y 66..934 of the 628x1000 picture). Logo, title, selections and footer all sit inside the glow box.
- Removed the broken outer accent lines. The theme glow and a thin theme line sit just inside the frame opening.
- Smooth scroll and highlight use the same follow speed everywhere, so scrolling does not bounce.
- Footer shows key caps for the keyboard (arrows, Enter, Bksp, F2).
- Menu detects the controller type: Xbox shows A/B icons, PlayStation shows cross/circle icons, with a d-pad icon. It switches to the icons of the input you used last.

## Version 0.9.5 (scroll fix, tab names, next batch)
- Scroll bounce fix: the slide animation and highlight snap played when the selected row changed (categories on the main menu, pages in page lists). Now they play only when a new list opens, so the highlight follows smoothly everywhere.
- Tab order: PLAYER, VEHICLE, TELEPORT, WORLD, SYSTEM, MENU, CREDITS. MOVE is renamed TELEPORT.
- Vehicle STYLE page is renamed MODS.
- New: Player > Main > Clean Up (washes off blood and wetness).
- New: Vehicle > Main spawner toggles: Despawn Previous Spawn, Auto Unlock Spawned, No Tracker on Spawn.

## Version 0.9.6 (vehicle spawner tab)
- New Vehicle > SPAWN page with all spawner options: Spawn in Vehicle, Despawn Previous Spawn, Auto Unlock Spawned, No Tracker on Spawn, Car Class, Car, Spawn Vehicle.
- Car Class scrolls through 16 game classes (Super, Sports, Sports Classics, Muscle, Coupes & Sedans, SUVs & Pickups, Off-Road, Vans & Buses, Motorcycles & Bicycles, Industrial & Utility, Police & Service, Emergency & Military, Special Versions, Helicopters, Planes, Boats).
- Car scrolls through the 301 cars in the chosen class. The list is from data/vehicles.txt. Changing the class resets the car to the first one in that class.

## Version 0.9.7 (spawn by model name)
- New Vehicle > SPAWN > Spawn by Model Name: an entry box opens in the menu. Type the model name (letters, digits, underscore), then Enter to spawn. Bksp deletes one letter. Esc cancels.
- The spawner options (Spawn in Vehicle, Despawn Previous, Auto Unlock, No Tracker) apply to name spawns too. The last typed name stays in the box for the next use.
- Invalid names and models that are not vehicles stop at once with a status message, with no long wait.

## Version 0.9.8 (fixes and next batch)
- Despawn Previous Spawn fix: the earlier spawned car is now marked as a mission entity so the game keeps it, and it is deleted before the new car is made (with a retry after one frame), as the old spawner does. The car you sit in is still kept until you are in the new one.
- Gravity fix: the gravity level is set again every half second, so it is not lost if the game resets it. The saved gravity level is applied at start.
- Vehicle > SPAWN moved directly under Vehicle > MAIN.
- Removed Spawn Vehicle from the SPAWN page. Press Enter on Car to spawn the shown car.
- New: Wanted Level now includes 6 Stars (level cap 6 and the game's 6-star score cap).

## Version 0.9.9 (despawn and gravity rework, next batch)
- Despawn Previous Spawn rework: the spawner now tracks every car it spawned. With Despawn Previous Spawn on, all earlier spawned cars (not the one you sit in) are deleted before the new car is made and again after you move into the new car, with a retry after one frame. Spawn logs now show the toggle state, tracked count and what exists.
- New: Vehicle > SPAWN > Delete Last Spawned and Delete All Spawned. These also show if vehicle deletion works in your game.
- Gravity rework: SET_GRAVITY_LEVEL is now called every frame while active. In addition, the player gets a fallback on foot: Low and Very Low cut the downward pull in the air (about 55% and 25% of normal), and None turns the player's own gravity off. Turning gravity back to Normal restores it.
- New: World > No Random Police (stops ambient police patrols from spawning).

## Version 0.9.10 (delete fallback, gravity fallback, money)
- Delete fallback: if DELETE_VEHICLE and DELETE_ENTITY both leave the car in the world, the menu releases it with SET_ENTITY_AS_NO_LONGER_NEEDED and drops it 2500 m below the world, so it is gone from sight. Delete steps are logged (delete 0x...: isVeh, afterDelete, generic after). Delete Vehicle now uses the same path.
- Despawn Previous and Delete All now remove a car from the tracked list once it is deleted or moved away.
- Gravity fallback now works without SET_PED_GRAVITY: while you or the car you drive are in the air, part of the downward pull is taken away (Low 55%, Very Low 25%, None 8%). Jumping goes higher and falling is slower.
- New: Player > Main > Money Amount ($10,000 to $1,000,000), Add Money, and Add to BuckMe. Replaces Add $50,000.

## Version 0.9.11 (Bank/Cash tab)
- All money options moved from Player > MAIN to a new Player > BANK/CASH tab, directly under MAIN: Money Amount, Add Money, Add to BuckMe.

## Version 0.9.12 (delete retries, remove money, ammo refill)
- Delete: the menu now tries four ways before the fallback: mission entity + DELETE_VEHICLE, DELETE_ENTITY, mission off + DELETE_VEHICLE, and SET_ENTITY_AS_NO_LONGER_NEEDED + DELETE_VEHICLE. Each step is logged as A, B, C, D.
- Delete fallback: freezes the car, hides it, turns off collision, and drops it 2500 m below the world with both coorder natives. Its z before and after is logged.
- Player > BANK/CASH: new Remove Money and Remove from BuckMe. Also Cash Cheat +$250,000 (the game's playercash cheat via ViceHook).
- Player > MAIN: new Refill Ammo (fills the magazine and 100,000 spare rounds for every weapon you hold out, via ViceHook's ammo records).

## Version 0.9.13 (Delete All fix, BuckMe fix)
- Delete fallback no longer freezes the car before moving it. Freezing blocked the move, so the car stayed in place. The fallback now hides the car, turns off collision, moves it down 2500 m, then freezes it there. It also uses the right argument count for SET_ENTITY_COORDS.
- Delete All Spawned now steps you out of a spawned car first, deletes every tracked spawn, and keeps a failed one in the list. The status shows how many are left in the world.
- Add to BuckMe: tries ViceHook's deposit first, then the game's own bank transaction (the same way the old menu adds to BuckMe). It logs before/after balance and a code.
- Remove from BuckMe: changes the bank item amount directly through the game's currency item list (signature-checked, SEH-guarded, keeps at least $1) because ViceHook cannot take money out of the bank.
- BuckMe actions log details to menu.log (lines that start with bank:).

## Version 0.9.14 (in-game updater)
- SYSTEM is now paged: SYSTEM > MAIN has Check for Updates at the top and Reset All Toggles, and SYSTEM > UPDATE has Check for Updates and Download & Install Update.
- Check for Updates reads the latest GitHub release of whosjono/Project-Unknown and compares its tag with the installed version. It shows "Update found! Download now!" or "No update needed."
- Download & Install Update downloads ProjectUnknown-<version>.zip from the latest release, unpacks it, copies the data files into plugins\Project Unknown\, renames the loaded plugin to ProjectUnknown.asi.old, and moves the new plugin into plugins\ProjectUnknown.asi. Restart the game to use the new version. Settings are not touched. If the version is already the latest, it reinstalls it.
- The footer now shows the exact version (0.9.14).

## Version 0.9.15 (GitHub name whosjono)
- GitHub links and the updater now point to whosjono/Project-Unknown (the account was renamed from 5oh2jd-blip).

## Version 0.9.16 (menu layout and update gating)
- Remove from BuckMe lowers only the BuckMe checking stack and keeps $1 in it. It no longer fails when the amount is larger than the stack (for example $9,999 from $10,000). Savings stacks are left alone.
- The separate MENU category is gone. Move Up, Move Down, Move Left, Move Right, Reset Position, Menu Size and Theme are now at the end of SYSTEM > UPDATE, under the update options.
- SYSTEM > MAIN now has only Reset All Toggles.
- Download & Install Update is greyed out and cannot be used until Check for Updates shows an update. It also greys out while a check or install runs.
- Menu logo now says "by whosjono".

## Version 0.9.17 (updater download fix)
- The updater now follows GitHub's download redirects (WinHTTP redirect policy ALWAYS). GitHub release files redirect to another host, so the download failed before.
- Check for Updates now shows the version after the update message, for example: "Update found! Download now! v0.9.17".
- After an install it says "Update installed! Please restart game to apply update!".
- Update failures and HTTP status codes are written to menu.log (lines starting with update:).

## Version 0.9.18 (BuckMe remove fix, layout, transparency)
- Remove from BuckMe now lowers all bank stacks (first stack first) and keeps $1 in each used stack, so it removes the chosen amount even when the bank has two stacks. It stops at the lowest reachable balance (small game extra plus $1 per stack).
- Menu panel and background are slightly more transparent.
- Move Up, Move Down, Move Left, Move Right, Reset Position, Menu Size and Theme are under SYSTEM > MAIN. SYSTEM > UPDATE has only Check for Updates and Download & Install Update.

## Version 0.9.19 (updater copy fix, auto close)
- Fixed the updater install: the unpacked plugin is copied with CopyFileW, which works across drives (temp is on C:, the game is on E:). Moving it failed across drives and left the old plugin in place.
- After an update it says "Update installed! Game will now close, relaunch to enjoy the update!" and closes the game after about 3.5 seconds so the new plugin loads on the next launch.

## Version 0.9.20 (wallet cash, BuckMe to $0, custom theme colors)
- Add Money and Remove Money now change the wallet cash item directly (with the game's HUD update), the same way BuckMe remove works. Add stops at the $20,000 wallet cap. Remove takes up to the current balance and can go down to $0. Both report the new wallet balance.
- Remove from BuckMe can now go down to $0 instead of stopping at $1 per stack. It lowers all bank stacks and logs every stack.
- Theme selector has 8 more presets: Pink, Teal, Indigo, Lime, Magenta, Sky, Rose and White.
- Theme selector has a Custom entry, with Custom R, Custom G and Custom B choices (0-255 each). The values are saved in settings.ini as ui_r, ui_g and ui_b.

## Version 0.9.21 (money through VISE, big update message, VISE 1.2.1)
- Add Money and Remove Money now use VISE's money native (`VISE::_ADD_CASH`). It changes the wallet item and updates the game's money display (HUD, map and wheel menu). Add stops at the $20,000 wallet cap. Remove goes down to $0. The old direct edit stays as a fallback.
- Remove from BuckMe now uses VISE's bank debit (`VISE::_BANK_DEBIT`). It books the game's own remove transaction, so the game counts the new balance and later bank payments still work. The old direct edit stays as a fallback.
- Update results now show as a big message across the middle of the screen, even when the menu is closed. After an install the game waits 5 seconds before it closes, so the message can be read.
- Needs VISE 1.2.1 or later.

## Version 0.9.22 (bigger menu, combat, camera, traffic, effects)
- Menu is about 10% bigger at every size setting (Small, Medium, Large, X Large).
- New: No Recoil toggle (PLAYER > MAIN). Lowers spread and recoil bloom and speeds up aim recovery for the weapon in your hands.
- New: First Person View toggle (PLAYER > MOVEMENT). Forces first person on foot until you turn it off.
- New: Siren Stops Traffic toggle (VEHICLE > MODS). Cars ahead give way and stop as if your siren were on.
- New: Rainbow Paint toggle (VEHICLE > MODS). Cycles the paint color of the car you drive.
- New: Screen Effect choice (WORLD): Off, Night Vision, Drunk, Underwater.
- All new options are saved in `settings.ini`.

## Version 0.9.23 (recoil and effect fixes, smooth rainbow, transparency, header line)
- No Recoil now uses VISE's weapon tuning API. It lowers spread, recoil bloom and speeds up aim recovery for the weapon in your hands. It needs VISE 1.2.1 or later.
- Screen Effect Night Vision, Drunk and Underwater now use the game's timecycle modifiers when loaded, with VISE timecycle values as a fallback. Drunk also makes the player stumble.
- Rainbow Paint now blends smoothly from one color to the next instead of switching at once.
- New: SYSTEM > MAIN > Transparency (0% to 80%). It changes how see-through the menu panel is and is saved as `ui_transparency` in `settings.ini`.
- Header title moved up and the divider line moved down, so the line no longer crosses the page title under the logo.

## Version 0.9.24 (effect and recoil fixes, slower rainbow)
- Screen Effect Night Vision, Drunk and Underwater now use the game's own 1.0.2.1 calls: the verified NightVision post effect with the night vision mode, and the game's `drunk` and `underwater` timecycle filters. The old screen values that made the view look wrong are gone.
- No Recoil now also lowers the minimum recoil, batch spread, run-and-gun spread and long-range minimum. This removes more of the kick.
- Rainbow Paint changes color slower (2.4 seconds per color) and eases in and out, so each color change is smooth.

## Version 0.9.25 (effect fix, smoother rainbow, player and vehicle batch)
- Screen Effect Night Vision now uses only the game's own night vision. The extra post effect from 0.9.24 was removed because it doubled the filter. Drunk and Underwater still use the game's `drunk` and `underwater` filters.
- Rainbow Paint now takes 4.5 seconds per color and only puts a paint part on the car when the nearest game color changes. The same paint is no longer put on again every frame.
- Player: No Critical Hits (PLAYER > MAIN) stops headshots and critical hits.
- Player: Never Drown (PLAYER > MAIN) turns off drowning.
- Player: Sprint Indoors (PLAYER > MOVEMENT) lets you sprint inside buildings.
- Player: No Restricted Areas (PLAYER > WANTED) clears the game's restricted area blocks.
- Vehicle: Bulletproof Tyres (VEHICLE > MAIN) stops your tyres from bursting.
- World: Blackout (No City Lights) (WORLD) turns off distant city lights.
- Teleport: Teleport to 4000 m (TELEPORT) sends you high above your current X and Y position.
- All new toggles are saved in `settings.ini`.

## Version 0.9.26 (blackout fix, smoother rainbow, player and vehicle batch)
- World: Blackout now also disables distant vehicle lights and holds both light calls on every frame, so city lights stay off better while driving around.
- Rainbow Paint now steps through 128 of the game's own paint colors in an order where each next color is close to the last. Each color change is small and happens every 0.32 seconds, so the paint looks much smoother. The game has no custom RGB paint, so the palette colors are still discrete.
- Player: Bulletproof, Fireproof, Explosionproof and Meleeproof (PLAYER > MAIN) give protection from bullets, fire, explosions and melee attacks.
- Vehicle: new VEHICLE > CONTROLS page with Auto Flip Upright toggle, Lock Doors toggle, Start Engine, Stop Engine, Open All Doors and Close All Doors.
- Screen Effect options are unchanged in this version.
- All new toggles are saved in `settings.ini`.

## Version 0.9.27 (blackout close lights, smoother rainbow)
- World: Blackout now also holds the game's light timecycle values at zero (artificial light intensity, artificial light power, window emissive, global emissive and light pollution), so near street lamps, lit windows and signs turn off too. It logs which of these values exist in `menu.log` (lines starting with `blackout:`).
- Rainbow Paint now steps through 207 of the game's own paint colors with smaller steps and changes every 0.24 seconds, so the paint looks smoother.
- Screen Effect options are unchanged in this version.

## Version 0.9.34 (GitHub credits)
- New: The in-game CREDITS page now lists VISE, ViceHook, Larp More Better and Kerosene with their GitHub links. Select a name and press Enter / A to open the link.
- Updated: README.md, CREDITS.md and the plugin README list the same GitHub credits with names and links.
- Screen Effect options are unchanged in this version.

## Version 0.9.36 (cleanup)
- Removed unused code, options and notes.
- Screen Effect options are unchanged in this version.

## Version 0.9.37 (Real Car Logos names)
- New: If Real Car Logos (robin00795) is installed in the game `mods` folder, the Vehicle > SPAWN Car list and spawn status show the real vehicle names from its full 2.3 vehicle list. If it is not installed, the normal game names stay.
- New: CREDITS page lists Real Car Logos (robin00795) with its GitHub link.
- Screen Effect options are unchanged in this version.

## Version 0.9.38 (Real Car Logos check)
- Fixed: The menu now finds Real Car Logos when `mods\carswap\noms_*.carpatch` name patches are removed. It checks `mods\carswap.dll` and the `mods\carswap` folder, so the vehicle spawner shows the real vehicle names again.
- Screen Effect options are unchanged in this version.

## Version 0.9.39 (Trailers & Trains category)
- New: The Vehicle > SPAWN Car Class list has a Trailers & Trains category with all 35 trailer and train models. Trailer names from Real Car Logos now show in the spawner.
- Screen Effect options are unchanged in this version.

## Version 0.9.40 (spawner upgrades)
- New: Search Car by Name finds cars across every class by car name or model name, with the Real Car Logos names when that mod is installed.
- New: Search Result, Favorite Car and Recent Car spawn on Enter, like Car.
- New: Favorite Current Car adds or removes the selected car. Up to 20 favorites are saved in settings.ini.
- New: Preset Slot (1 to 3), Save Spawn Preset and Spawn Preset save a car and the four spawn toggles, and spawn it later.
- New: Recent Car keeps the last 8 spawned cars. Spawn Random Car spawns any car from the full list.
- Updated: Built and checked with VISE 1.2.2 (ABI and APIs unchanged; no menu rebuild needed for 1.2.2 itself).
- Screen Effect options are unchanged in this version.

## Version 0.9.41 (player, vehicle and world options)
- New Player > MAIN toggles: Explosive Ammo and Fire Ammo give special bullets while your gun fires. One-Hit Kill makes your shots deal heavy damage.
- New Vehicle > MODS toggles: High Beams, Light Show (flashing hazard lights and high beams) and Horn Boost (hold E to boost forward, up to about 245 km/h).
- New World choices: Wind (Natural, Calm, Light, Strong, Gale), Puddles (Natural, Dry, Damp, Wet) and Ocean Waves (Natural, Calm, Rough, Storm).
- New World actions: Clear Area (100 m) removes nearby traffic and peds. Clear Nearby Peds removes nearby peds only.
- New Weather option: Blizzard.
- All new toggles and choices are saved in settings.ini.
- Screen Effect options are unchanged in this version.


## Version 0.9.42 (powers, teleport and vehicle extras)
- New Player > POWERS page: Explosive Punch (a melee hit makes a blast ahead of you), Air Glide (hold Space while falling to slow the fall and move forward) and Velocity Dash (action: dash forward along the camera).
- New Teleport actions: Teleport to Nearest Road (snaps you or your car to the closest road or path) and Bring Last Vehicle (moves your last car to 5 m in front of you).
- New Vehicle > MAIN toggle: Vehicle Invisible hides the car you drive. Turn it off or leave the car to show it again.
- All new toggles are saved in settings.ini.
- Screen Effect options are unchanged in this version.

## Version 0.9.43 (weapon and combat tab)
- New top-level WEAPON & COMBAT tab. All weapon and combat options moved there from PLAYER > MAIN and PLAYER > POWERS: Infinite Ammo, Refill Ammo, No Recoil, No Critical Hits, Explosive Ammo, Fire Ammo, One-Hit Kill, Explosive Punch, Bulletproof, Fireproof, Explosionproof and Meleeproof.
- New WEAPON & COMBAT gun modes (only one can be on at a time): Explosion Gun makes each shot blast at the aim point 35 m ahead. Lightning Gun calls a lightning strike at the aim point. Teleport Gun moves you or your car to the aim point.
- New Vehicle > MAIN action: Smash All Windows breaks the glass on the car you are in.
- Category names in the category list now shrink to fit if they are long.
- All new toggles are saved in settings.ini.
- Screen Effect options are unchanged in this version.

## Version 0.9.44 (dependency check and SDK update)
- Updated the bundled ViceHook SDK headers to 0.38.1 (was 0.33.0) and rebuilt the plugin. No menu options changed.
- Checked the menu's upstream projects: VISE 1.2.2, Larp More Better 0.9.1 and Real Car Logos 2.3 are already the latest releases. Kerosene has 0.15.5-alpha; it is not part of this menu (credit link only).
- The VISE 1.2.2 bundle pins ViceHook 0.34.0 at runtime, so the game's ViceHook.dll was left as installed.
- Screen Effect options are unchanged in this version.

## Version 0.9.45 (gravity, weather and traffic extras)
- New Player > POWERS: Zero Gravity toggle turns gravity off for you and the car you drive. On foot, hold Space to float up. Gravity returns when you turn it off.
- New Player > POWERS action: Gravity Well places a pull vortex 14 m ahead of the camera for 6 seconds. It pulls people and vehicles inside a 28 m radius.
- New World toggle: Freeze Weather holds the current weather. A new weather choice still works while it is on.
- New World action: Fill Traffic & Peds fills the street around you with traffic and people at once.
- Traffic Density and Pedestrians now have an x3 choice. Traffic above x1 now raises the game's traffic cap, so x1.5, x2 and x3 really give more cars.
- All new toggles are saved in settings.ini.
- Screen Effect options are unchanged in this version.

## Version 0.9.46 (powers fix and movement extras)
- Fixed: Air Glide, Velocity Dash, Explosive Punch, Gravity Well and Noclip now use the camera direction in radians, which is what this game returns. Before, the aim direction was wrong, so a gravity well could land away from the crosshair and a dash could push the wrong way.
- Fixed: Velocity Dash now turns ragdoll off for the dash, like the working VISE example, so the game keeps the dash speed.
- Fixed: Air Glide keeps the fall speed at 2.2 m/s and adds forward speed along the camera.
- Fixed: Zero Gravity now also sets ped gravity off, and logs on, off and the Space float up.
- Fixed: Gravity Well reports in the log when the game refuses to make a well.
- New Player > POWERS action: Sky Leap launches you straight up about 25 m on foot.
- New Teleport actions: Teleport to Aim Point (40 m ahead of the camera, snapped to the ground when possible), Move Up 25 m, Save Position 2 and Go to Position 2.
- New World action: Delete All Trains removes the trains on the map.
- The second saved position is saved in settings.ini.
- Screen Effect options are unchanged in this version.

## Version 0.9.47 (player customization batch)
- New top-level CUSTOMIZATION tab with five pages: MODEL, WARDROBE, CLOTHING, HAIR and BODY.
- MODEL: ped group and model choice (24 groups, 2715 ped models), Change to Selected Model, Back to My Character, Random Model (This Group), Model by Name..., Play as Nearest NPC, and four saved model slots. Press Enter on the Model choice to change to it. A model change is refused in a vehicle or while the game is saving. The game's own saves wait while you are another model, so a save cannot store the model.
- WARDROBE: five outfit slots (Save Current Outfit to Slot, Wear Outfit from Slot, Clear Outfit Slot), Save Nearest Clothes to Slot, Wear Nearest Person's Clothes, Restore Original Outfit (a backup of your look is made on your first change), Remove Hat, Glasses, Helmet, Refresh Worn Pieces and Take Off Selected Worn Piece.
- CLOTHING: Clothing Category and Clothing Gender filters, List Clothing in Category, Search Clothing by Name..., a clothing match choice, Wear Selected Clothing, Wear Nearest Person's Clothes and Wear Nearest Person's Full Look. The list has 6312 clothing and cosmetic items with names, gender tags and item hashes; it needs no vicerpf.
- HAIR: Hair Gender filter, List All Hair Styles, Search Hair by Name..., Hair Style choice, Wear Selected Hair Style, Remove Hair (Bald), Wear Nearest Person's Hair (Full Look) and Restore Original Outfit.
- BODY: Refresh Body Controls, Body Control choice, Increase Selected (+0.25), Decrease Selected (-0.25), Reset Selected to 0 and Restore All Body Controls.
- Notes: outfit slots and the original-look backup are kept for the game session only. Saved model slots are kept in settings.ini. Clothing and hair names, categories and genders come from the Kerosene wardrobe catalogue by ACDevkit (MIT License).
- Screen Effect options are unchanged in this version.

## Version 0.9.48 (Save Garage batch)
- New CUSTOMIZATION page NPC CLOTHES with Save Garage data: NPC Slot filter (All NPC Clothes, Jewelry & Watches, Accessories, Tops, Bottoms, Shoes, Underwear, Full Body, Other), NPC Body filter, List NPC Clothes (Save Garage), Search NPC Clothes..., NPC Item choice and Wear Selected NPC Item. The list has 4822 NPC clothing, jewelry, watch, bracelet, chain and accessory items with readable names, body tags and item hashes.
- Added Save Garage named chains (Kodak Black's Chain, Roxy's Chain (Silver and Gold), Sexyy Red's Chain, Boobie Ike's Chain, Raymond's Chain, The Hunt Necklace) and Save Garage try-on watches and necklaces (Crowex Ambassador, Submerge and Octane, Riviere necklace).
- HAIR page now also lists 68 Save Garage NPC hair styles: NPC-only locs, twists, braids and cornrows, plus named character hair such as Mandy, Vicki, Valentina and Sexyy Red. Save Garage hair styles wear with their own item state.
- MODEL page group list now has 26 groups: Save Garage cast (33 named story characters) and Save Garage characters (920 named NPC models).
- Item state fix: clothing, jewelry and hair are now put on with their full item+state pair (base state 0x44E21C90 and other item states), so items with non-base states show correctly.
- CREDITS page and GitHub docs now credit Save Garage (NotHGM) with its GitHub link. Save Garage data is used under GPL-3.0.
- Notes: Save Garage NPC-only pieces may be swapped back to defaults by the game after a save/load, and some NPC-only pieces may not show. Hair removal, outfit backup and Restore Original Outfit are unchanged. Check menu.log lines starting with wear: and savegarage: after a test.
- Screen Effect options are unchanged in this version.

## Version 0.9.49 (menu layout batch)
- Long menu pages are now split into sub-pages so each page has fewer rows and the menu looks cleaner.
- PLAYER: MAIN is now MAIN (7 items) and STEALTH & FOCUS (6 items).
- CUSTOMIZATION: MODEL moved saved model actions to a new SAVED MODELS page (3 items), and WARDROBE is now WARDROBE (7 items) and WORN PIECES (4 items).
- WEAPON & COMBAT is now a paged category: WEAPONS (7 items), WEAPON EFFECTS (4 items) and DEFENSES (4 items).
- VEHICLE: MAIN is now MAIN (5 items) and REPAIR & CLEAN (6 items); SPAWN is now SPAWN (9 items) and PRESETS & RECENT (9 items); HANDLING is now HANDLING (8 items) and STUNTS (4 items); MODS is now MODS (4 items) and LIGHTS & FX (5 items).
- TELEPORT is now a paged category: TELEPORT (8 items) and SAVED POSITIONS (4 items).
- WORLD is now a paged category: WEATHER & TIME (5 items), ENVIRONMENT (8 items) and POPULATION & FX (6 items).
- SYSTEM: MAIN is now UI LAYOUT (6 items) and APPEARANCE (6 items), with the UPDATE page unchanged.
- The CREDITS page now uses the Save Garage link for the Save Garage row, and its rows fit the panel with 8 credits.
- Screen Effect options are unchanged in this version.

## Version 0.9.50 (world visions fix)
- Screen effects in WORLD > POPULATION & FX > Screen Effect now use ViceHook's held time-cycle modifier calls, so Night Vision, Drunk and Underwater stay on and draw correctly.
- Night Vision now uses the game's own EquipmentNightVision look held at full strength. Drunk uses the game's drunk look. Underwater uses underwater, with uw_tc_mod as a fallback.
- Turning a screen effect off, changing it, or Reset All Toggles now clears the held time-cycle look and night vision cleanly.
- The joaat hash helper now lower-cases names like the game does, so mixed-case names such as EquipmentNightVision hash correctly.
- menu.log now logs the time-cycle name, hash and result for each screen effect try, plus the 900 ms check line.
- Screen Effect options are Off, Night Vision, Drunk and Underwater.

## Version 0.9.51 (vehicle workshop batch)
- VEHICLE now has a full workshop with pages: PAINT, BODY & WRAPS, WHEELS, INTERIOR, PERFORMANCE and EXTRA & SEARCH. The old MODS page is replaced.
- PAINT: Primary, Secondary, Third, Fourth and Fifth paint slots with 32 colour presets. Paint Type lists the paint types for the current car, with Apply Paint Type and Remove Paint Type.
- BODY & WRAPS: all body, wrap, livery, sticker, light and plate slots for the current car, with part list, Apply Selected Part and Remove Part from Slot.
- WHEELS: rims from the game's rim style list, plus wheel size, rim size, wheel width, camber, spacing, ride height, tyres, brake discs and calipers. Rims and wheels positions cannot be removed.
- INTERIOR: window tints, interior, seats, steering wheel, speakers and other interior slots.
- PERFORMANCE: engine, brakes, transmission, suspension, nitrous, induction, exhaust, armour and other performance slots.
- EXTRA & SEARCH: police, emergency and advanced slots, plus Search Any Part by Name and Apply Any Part Result for any part in the game.
- Each slot page has Search Slot Part by Name and Show All Slot Parts. Parts are filtered to the current car's listed parts where the data has them, with extra shared parts (wheel steps, tints, upgrades) included.
- The part catalogue comes from Kerosene's vehicle data (slot names, part names, model part lists and rim styles), bundled in the menu.
- Vehicle > LIGHTS & FX now holds Police Siren and Siren Stops Traffic. Primary and secondary paint now paint slots 1 and 2 directly; third, fourth and fifth are saved too.
- menu.log now writes workshop lines for model part loading, part apply/remove results and part searches.

## Version 0.9.52
- Vehicle > PAINT now has Save Garage paint colours: SG Paint Slot, SG Colour (669 body and special colours) and Apply SG Colour.
- Save Garage paint finish names and plate design names now replace generic part names in the workshop, paint type list and part search.

## Version 0.9.53 (loadout, body, clothing and vehicle mods)
- WEAPON & COMBAT now has a LOADOUT page: choose a weapon category and weapon, then Give Selected Weapon, Refill Ammo for Selected Weapon, Give All Weapons in Category, Give All Weapons (Full Loadout) and Refill All Ammo.
- LOADOUT also has Weapon Aim Stats: Laser Accuracy (Selected Weapon), Reset Aim Stats (Selected Weapon) and Reset All Aim Stats, using ViceHook weaponStatSet and weaponStatClear.
- Clothing, hair, NPC clothes and worn pieces now use ViceHook pedWornEquip with the game's 12-byte item key, so items show on the player. A failed equip takes off the old piece of the same category and tries again.
- The clothing, hair, NPC clothes and worn pieces lists now load automatically when a page opens. Pressing Enter on a worn piece takes it off.
- CUSTOMIZATION > BODY is now 36 named body sliders (Chest Fat, Breast Size, Belly Fat, Biceps, Hip Width, Neck Muscle and so on) with +0.10, -0.10, +0.25, -0.25, Reset Selected and Reset All Body Parts. Slider values are saved and re-applied.
- VEHICLE pages are now: MODS AND PAINT, SPAWN, PRESETS & RECENT, MAIN, REPAIR & CLEAN, FUEL & KEYS, DRIVE, HANDLING, STUNTS, LIGHTS & FX. Auto Flip Upright, Lock Doors, Start Engine, Stop Engine, Open All Doors and Close All Doors moved to MAIN.
- MODS AND PAINT is one page for every vehicle mod: Mod Area (Paint, Performance, Body & Wraps, Wheels & Tires, Interior, Lights & Plates, Extra & Search), Type, Part, Apply Selected, Remove from Type, Search Type Part by Name, Show All Type Parts, Search Any Part by Name, Any Part Result and Apply Any Part Result.
- In MODS AND PAINT every type is listed separately, with only its own parts: performance types (Engine, Brakes, Transmission, Suspension and so on), body and wrap types, wheel and rim types, and interior types each have their own part list.
- Paint area types: Primary, Secondary, Third, Fourth and Fifth Paint Colour with the 669 Save Garage colour names, plus Paint Type (Finish).
- Paint Type (Finish) now applies all three layer parts of the finish, so paint types work. Colour shift finishes are labelled by their film value.
- menu.log now writes loadout, body slider and wear lines.
## Version 0.9.54 (weapon give fix, clothes fix, vehicle pages, shorter lists)
- Weapons now give through the game's own inventory give (VI_GIVE_ITEM_TO_PED_ASYNC), then go in your hand. Give Selected Weapon, Give All Weapons in Category and Give All Weapons (Full Loadout) use it.
- Clothing, hair and NPC clothes now build the item key with the game's own key builder, load the asset, then put the piece on with the game's equip command. The old piece of the same category is taken off first.
- VEHICLE now has one page for each upgrade group: PAINT & COLOURS, PERFORMANCE, BODY & WRAPS, WHEELS & TIRES, INTERIOR, LIGHTS & PLATES and EXTRA & SEARCH. The Mod Area choice is gone.
- PAINT & COLOURS has a Colour Group choice (Reds, Blues, Greens, Blacks & Darks and so on), so colours are split into short lists.
- Long part lists are split into Part Page choices of 30 items.
- Holding an arrow, W, A, S or D key now repeats through lists. Shift + Up/Down and Page Up/Page Down jump 10 rows.
- Every word and in the menu is now &.
## Version 0.9.55 (weapon customization, MODS page, accessories fix)
- WEAPON & COMBAT has a new CUSTOMIZE WEAPON page under LOADOUT: pick a weapon category and weapon, then Part Slot (barrels, muzzles, optics, stocks, magazines, camo, colours, finishes and so on), Part, Fit Selected Part, Take Off Part in Slot, List Fitted Parts and Redraw Weapon.
- Parts, attachments, colours and variants are booked into the gun's own item slots and fitted the way the game fits them. Parts come from Kerosene's weapon mod catalogue (ACDevkit, MIT).
- VEHICLE has a MODS page again: every vehicle part in one tab, with Mod Type, Type Page, Colour Group, Part, Part Page, Apply Selected, Remove from Type, Search Type Part by Name, Show All Type Parts, Search Any Part by Name, Any Part Result and Apply Any Part Result.
- The split upgrade pages (PAINT & COLOURS, PERFORMANCE, BODY & WRAPS, WHEELS & TIRES, INTERIOR, LIGHTS & PLATES, EXTRA & SEARCH) are still there.
- Wearing a Save Garage accessory or jewelry item no longer takes off every other accessory. Only pieces of the same worn slot come off.
- Save Garage items now try the item's own body first, then the current body, so fewer items go on the wrong body.
## Version 0.9.56 (new MODS page)
- VEHICLE has one new MODS page. It holds the vehicle upgrade rows only: Area (Paint, Performance, Body & Wraps, Wheels & Tires, Interior, Lights & Plates, Extra & Search), Type, Colour Group, Part, Part Page, Apply Selected, Remove from Type, Search Type Part by Name, Show All Type Parts, Search Any Part by Name, Any Part Result and Apply Any Part Result.
- The old MODS page (Mod Type and Type Page) is gone.
- The split upgrade pages (PAINT & COLOURS, PERFORMANCE, BODY & WRAPS, WHEELS & TIRES, INTERIOR, LIGHTS & PLATES, EXTRA & SEARCH) are gone.
## Version 0.9.57 (camera moves with the menu open)
- While the menu is open, the camera can move. Mouse movement turns the camera. The right pad stick turns the camera.
- Keys, pad buttons, the left pad stick, triggers, mouse clicks and the mouse wheel are still blocked.
## Version 0.9.58 (weapon customization fix, in-hand & loadout only)
- Weapon customization now books parts through the game's own inventory transaction first, then the add request. It also finds the right slot owner on the gun, swaps a unique variant for the standard base part when needed, refuses a second finish, & draws the gun again after a fit.
- Weapon customization fixes the 1.0.2.1 byte check to accept the larp launcher's patched routine entries (larp.exe puts a jump at one entry). Before this, the feature switched itself off at start.
- CUSTOMIZE WEAPON now lists only the weapon in your hands & the weapons in your current loadout. The Weapon Category & all-weapon list are gone from this page.
- A weapon you give from LOADOUT now gets its base part, so its parts can show.
## Version 0.9.59 (weapon customization: add request fallback)
- Weapon customization now falls back to the game's add request with the owner and slot named when the slot search offers no slot of the gun's base part. Before this, that booking failed with "no slot for this part".
- Weapon customization now writes each offered slot (owner, type, room) to menu.log, so a failed booking says why.
## Version 0.9.60 (body sliders through the game's setter; weapon slot owner from the game)
- BODY sliders now write the game's own body values directly (the same route the old menu used). The installed ViceHook's body setter returned false on this game, so the sliders did nothing before.
- BODY sliders are held every frame, so values the game resets stay set.
- Weapon customization now uses the slot owner the game's slot search offers when that owner is not on the gun copy read first: it tries the other copies of the gun, then books the part under the offered owner.
## Version 0.9.61 (body sliders per character; wider body caps)
- BODY sliders are now saved for each story character: Jason and Lucia each keep their own body values, in settings.ini as body_j_* and body_l_*. Older body_* values load for both.
- BODY sliders are held for the story character you play now, and switch to that character's own values when the game swaps characters.
- BODY slider caps are wider: -2.00 to +5.00 instead of -0.50 to +1.50.
## Version 0.9.64 (story character by model)
- Story character detection now uses the ped's own model (Jason player_story000_01, Lucia player_story000_00), so the BODY sliders are saved for the right character.
## Version 0.9.65 (more world options)
- WEATHER & TIME: new quick time actions Morning (07:00), Noon (12:00), Sunset (19:00) and Midnight (00:00). New Natural Weather action hands weather back to the game (it clears the forced weather & turns Freeze Weather off).
- ENVIRONMENT: new Clear Radius list (25 m, 50 m, 100 m, 250 m) sets how far Clear Area and Clear Nearby Peds reach.
- ENVIRONMENT: new Keep Area Clear toggle clears traffic & peds around you every 1.5 s (same radius as Clear Radius).
- ENVIRONMENT: new Peds Flee From You toggle makes ambient peds run from you.
- POPULATION & FX: new Reveal Map action clears the fog from the pause map. Press it twice within 4 s to confirm; the game saves the cleared fog.
## Version 0.9.66 (more teleport options)
- TELEPORT: new TELEPORT TOOLS page with Undo Last Teleport (goes back to where you were before your last teleports, up to 10), Move Forward 25 m, Move Back 10 m, Move Left 10 m, Move Right 10 m, Move Up 100 m and Go to Last Spawned Car.
- TELEPORT: new PLACES page with 27 named places from the community map data (Ocean Beach Boardwalk, Vercetti Estate, Vice City Airport Runway, Port Gellhorn Raceway, Ambrosia Medical Center, Hamlet Main Prison, St. Lucia Lighthouse and more). Pick a place, then press Teleport to Place. It finds the ground at that map position.
- Every teleport (waypoint, saved positions, place, aim point, nearest road, step moves, 4000 m) now remembers where you came from for Undo Last Teleport.
## Version 0.9.67 (NPC HAIR page)
- CUSTOMIZATION has a new NPC HAIR page. It lists the 68 NPC hair styles from Save Garage (locs, twists, braids, cornrows & named character hair), with NPC Hair Body filter (All, Men, Women).
- NPC HAIR has Search NPC Hair by Name..., a NPC Hair Style list and Wear Selected NPC Hair. Wearing an NPC hair style takes off your current hair first, like the HAIR page.
- NPC hair list & search results show NPC hair styles: 68, and log savegarage: npc hair ... to menu.log.
## Version 0.9.68 (Powers & Wardrobe fixes)
- POWERS fixed. The game drops a set velocity on the player a moment after it starts, so Air Glide, Velocity Dash, Sky Leap & Zero Gravity now push the player each frame. Zero Gravity floats you up while you hold Space (gravity off keeps you hovering).
- Gravity Well fixed. The game create-well call failed every time, so the well now pulls nearby peds & vehicles toward the point 14 m ahead of the camera for 8 seconds.
- WARDROBE outfits fixed. Outfit slots now save every worn piece with its item key and put the pieces back by key. Wear Outfit from Slot, Restore Original Outfit, Wear Nearest Person's Clothes & Full Look use the same way.
- Outfit logs now read outfit: pieces N, removed N, put N, failed N. menu.log also has power: sky leap, dash: 26 m/s, gravity: well spawned, zerog: float up & glide: start.
## Version 0.9.69 (Explosive Punch fix)
- Explosive Punch fixed. The old check asked the game melee native with one argument, so it never fired. It now looks for a locked melee target and for a nearby person's health drop within 4 m of you.
- A landing punch puts an explosion at the target, or 2.6 m ahead of the camera when there is no target (650 ms gap between blasts). menu.log gets punch: blast.
## Version 0.9.70 (Jiggle physics in BODY)
- BODY has a Jiggle Physics toggle, Jiggle Area (Breasts & Butt, Breasts Only, Butt Only) & Jiggle Strength (Light, Normal, Strong).
- While Jiggle Physics is on, the left & right breast bones and butt bones move on damped springs as you run, stop, turn or land. They move up to 4.5 cm through ViceHook bone transforms.
- Settings are kept in settings.ini as jiggle, jiggle_area & jiggle_strength. menu.log gets jiggle: on / jiggle: off, and a warning if the bone pose hook is not available.
## Version 0.9.71 (Cleanup & speed)
- Removed unused code: old paint name & colour tables, unused outfit-collection native ids, unused VISE timecycle wrappers & types, unused game native ids, old money helper, unused UI constant & rounded-rectangle drawing helper.
- Speed: body sliders are re-applied every 250 ms instead of every frame, traffic & ped density every 750 ms, body labels rebuild only when the character changes, the story character lookup is cached by model, speedometer speed is read only when the speedometer is shown, and Zero Gravity stops at once when it is off.
- No menu option changed.
## Version 0.9.72 (Body sliders)
- Body sliders apply every frame again, as in 0.9.70. The 250 ms hold in 0.9.71 is removed.
## Version 0.9.73 (Profiles, powers line, Menu key, last action log)
- SYSTEM has a new PROFILES page: Profile Slot (A, B or C), Save Settings to Profile, Load Settings from Profile & Delete Profile. Profiles are kept in `Project Unknown/profiles/` as `profile_a.ini`, `profile_b.ini` & `profile_c.ini`. Copy a file out to keep a copy, or in to import one.
- A small line in the top-left corner shows which powers are on while the menu is closed (God, Invisible, Noclip, Super Jump, Fast Run, Air Glide, Zero Gravity, Explosive Punch, Explosion Gun, Lightning Gun, Teleport Gun, Gravity change) with the menu key in brackets. It is hidden when no power is on.
- SYSTEM / UI LAYOUT has a new Menu Key choice (F1 to F12, default F2). The menu footer & the powers line show the chosen key. Settings keep it as menu_key.
- The mouse wheel moves the selection in every list while the menu is open.
- menu.log gets a `use: <item>` line before each menu action & toggle runs, so the last action shows after a crash.
## Version 0.9.74 (Start-up self-test)
- At start-up the menu checks the ViceHook functions it uses (59 exports), key ViceHook features, the game build & its 205 game native ids. It writes one short report to menu.log, with `selftest:` lines.
- Each missing native or ViceHook function gets its own line. The last line says `selftest: result all OK` or `selftest: result N problems`.
- The report also shows if the player ped was found, the number of input hooks, and if the VISE core weapon tuning export is ready.
## Version 0.9.75 (Full look presets)
- CUSTOMIZATION has a new FULL LOOKS page: Look Slot (Look 1 to Look 5), Save Full Look to Slot, Wear Full Look from Slot & Clear Look Slot. Press Enter / A on the slot to wear it.
- One slot keeps the whole look: worn clothes & hair pieces, the 36 body slider values, & the jiggle toggle with its area & strength. Wearing a look puts the clothes & hair back, sets every body slider (parts not in the look go back to 0) & uses the saved jiggle settings.
- Looks are kept in `Project Unknown/looks.ini` and stay after a restart.
- Body sliders now also hold reset (0) values for the character each frame.
## Version 0.9.76 (Clothing search & recent clothes)
- CLOTHING has a new Recent Clothing choice & Wear Selected Recent Clothing action. It keeps the last 12 clothes you put on for quick wear. WARDROBE has the same two items.
- Changing Clothing Category or Clothing Gender now rebuilds the clothing list at once, so the category & sex filters always show the matching items.
- Recent clothes are kept in settings.ini as recent_cloth_ lines, so they stay after a restart.
