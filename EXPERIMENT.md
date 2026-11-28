## Dual-game PS4 package 0.03

The launcher and both engines share one executable. During shadPS4 testing, using SDL_Init(VIDEO) in the launcher caused both engines to skip their own video-surface initialization. Initializing the native scanout directly lets the selected engine initialize SDL video normally. The launcher's data check uses the size of tyrian.hdt obtained through stdio. The initial stat-based check failed on known-good external data.

The local dual-game PKG contains 106 Tyrian 2.1 files and 99 Tyrian 2000 files. PkgTool validated the package and the build script read back all 218 entries. SHA-256 is 394b382e2ef1ff7442a1889b8a98b9211f693de2a67f5f8053f9d7b2b7b49012.

The packaged executable was extracted and started in shadPS4 using a separate profile with no external game data. Controller input selected each menu entry on separate launches. The 2.1 engine opened /app0/data and entered the Tyrian level. The 2000 engine opened /app0/data2000 and entered Asteroids in the fifth episode. Gameplay captures and logs are in out/dual03. The console tester subsequently confirmed that the all-in-one package works on a physical PS4. The published PKG has the same SHA-256 as the file read back from the console.
