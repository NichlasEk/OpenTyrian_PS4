## Save-slot keyboard in 0.06

The hardware tester confirmed high-score entry worked. The other player's photo shows the manual save-slot name dialog. In an isolated shadPS4 profile, 0.05 Tyrian 2.1 reproduced that dialog in Episode 1 before the first flight. Both engines had separate desktop text-entry loops for this screen.

The extracted 0.06 all-in-one executable ran in shadPS4 from two new profiles. In both games, Full Game → Game Menu → Options → Save Game → slot 1 opened the controller keyboard. Entering AB and pressing Options wrote AB to the first slot in each engine's on-disk save file. Editing the name and cancelling retained AB in both lists. Captures are under `out/save06/`. Physical verification of the save-slot fix remains pending.

## Episode 1 high-score report and 0.05 test package

In Cordial shadPS4, the extracted 0.04 Tyrian 2.1 release executable displayed the keyboard at 74,040 points. To reach the existing episode-end check quickly, an isolated copy of the Episode 1 script granted the ENGAGE ship and jumped to the ending in place of loading the first level. This run used modified game data.

The 0.05 all-in-one package passed extraction and comparison of all 218 payload files. Both engines ran from its extracted executable with stock packaged data and separate emulator profiles. From single-player Episode 1 flight, L3 + R3 → Level → High Score led through the score summary to the keyboard. Both engines accepted ABC and displayed it in first place at 109,500 after Options. Tyrian 2000 also jumped from Tyrian to Asteroid 1 through the Level row before taking the high-score shortcut. Captures are under `out/highscore05/` (t21-shot-table.png and t2000-shot-table.png). The checks cover on-screen entry and ranking. Persistence after restart and physical hardware remain unverified.

## DualShock controls and high-score entry in 0.04

Cordial shadPS4 ran the executable extracted from the dual-game PKG. In Tyrian 2000 the L3 + R3 chord opened the cheats menu, both switches changed to ON, and Circle returned to the game. Captures are in `out/test04/release-cheats.png` and `out/test04/release-resumed.png`.

A separate test executable linked the same platform and engine code with a test entry point for each engine. The test selected the joystick menu’s Fire row twice and Change Fire once. Controller input produced SQUARE, SQUARE and R2 in both engines. Their separate configuration files contained BTN 7 for Fire and BTN 10 for Change Fire. Starting with 5 shield and 3 armor, a 20-point hit with No Hits left 5 shield and 3 armor. With No Deaths it left 0 shield and 1 armor, with the ship alive.

The test entry point seeded a qualifying episode 1 score and called the normal episode transition. Both engines displayed the keyboard, accepted letters, space and deletion, stored the resulting name in their score table and returned from the transition in episode 2. Logs and screenshots are in `out/test04/`. The test entry points are local to that directory. Physical PS4 verification is pending for 0.04.

Both release packages passed extraction and payload comparison. The dual-game package contains 218 files and has SHA-256 `1da86473099b0f0e700bfc360065f8ba969fd95c427852936a48e59a8fa3608d`.

## Dual-game PS4 package 0.03

The launcher and both engines share one executable. During shadPS4 testing, using SDL_Init(VIDEO) in the launcher caused both engines to skip their own video-surface initialization. Initializing the native scanout directly lets the selected engine initialize SDL video normally. The launcher's data check uses the size of tyrian.hdt obtained through stdio. The initial stat-based check failed on known-good external data.

The local dual-game PKG contains 106 Tyrian 2.1 files and 99 Tyrian 2000 files. PkgTool validated the package and the build script read back all 218 entries. SHA-256 is 394b382e2ef1ff7442a1889b8a98b9211f693de2a67f5f8053f9d7b2b7b49012.

The packaged executable was extracted and started in shadPS4 using a separate profile with no external game data. Controller input selected each menu entry on separate launches. The 2.1 engine opened /app0/data and entered the Tyrian level. The 2000 engine opened /app0/data2000 and entered Asteroids in the fifth episode. Gameplay captures and logs are in out/dual03. The console tester subsequently confirmed that the all-in-one package works on a physical PS4. The published PKG has the same SHA-256 as the file read back from the console.
