## DualShock controls and high-score entry in 0.04

Cordial shadPS4 ran the executable extracted from the dual-game PKG. In Tyrian 2000 the L3 + R3 chord opened the cheats menu, both switches changed to ON, and Circle returned to the game. Captures are in `out/test04/release-cheats.png` and `out/test04/release-resumed.png`.

A separate test executable linked the same platform and engine code with a test entry point for each engine. The test selected the joystick menu’s Fire row twice and Change Fire once. Controller input produced SQUARE, SQUARE and R2 in both engines. Their separate configuration files contained BTN 7 for Fire and BTN 10 for Change Fire. Starting with 5 shield and 3 armor, a 20-point hit with No Hits left 5 shield and 3 armor. With No Deaths it left 0 shield and 1 armor, with the ship alive.

The test entry point seeded a qualifying episode 1 score and called the normal episode transition. Both engines displayed the keyboard, accepted letters, space and deletion, stored the resulting name in their score table and returned from the transition in episode 2. Logs and screenshots are in `out/test04/`. The test entry points are local to that directory. Physical PS4 verification is pending for 0.04.

Both release packages passed extraction and payload comparison. The dual-game package contains 218 files and has SHA-256 `1da86473099b0f0e700bfc360065f8ba969fd95c427852936a48e59a8fa3608d`.

## Dual-game PS4 package 0.03

The launcher and both engines share one executable. During shadPS4 testing, using SDL_Init(VIDEO) in the launcher caused both engines to skip their own video-surface initialization. Initializing the native scanout directly lets the selected engine initialize SDL video normally. The launcher's data check uses the size of tyrian.hdt obtained through stdio. The initial stat-based check failed on known-good external data.

The local dual-game PKG contains 106 Tyrian 2.1 files and 99 Tyrian 2000 files. PkgTool validated the package and the build script read back all 218 entries. SHA-256 is 394b382e2ef1ff7442a1889b8a98b9211f693de2a67f5f8053f9d7b2b7b49012.

The packaged executable was extracted and started in shadPS4 using a separate profile with no external game data. Controller input selected each menu entry on separate launches. The 2.1 engine opened /app0/data and entered the Tyrian level. The 2000 engine opened /app0/data2000 and entered Asteroids in the fifth episode. Gameplay captures and logs are in out/dual03. The console tester subsequently confirmed that the all-in-one package works on a physical PS4. The published PKG has the same SHA-256 as the file read back from the console.
