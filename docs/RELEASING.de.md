# Release erstellen

[English](RELEASING.md) | **Deutsch**

1. Version in `win7/src/app.h` (`RKT_VERSION_W`), `win7/res/app.rc` und
   `win7/res/app.manifest` anheben.
2. Release-Notes in `docs/release-notes/<version>.md`, Englisch und Deutsch
   (Aufbau wie die vorigen).
3. Paket bauen: `tools/package.sh <version>` → `dist/RetroKeyboardTester-<version>-win7-10.zip`
   + `.sha256`. Inhalt: `RKT7.exe`, `LIESMICH.txt` (Deutsch/Englisch) und `layouts\` (Beispiel-Layoutdateien).
4. Prüfen: `i686-w64-mingw32-objdump -p win7/build/RKT7.exe | grep 'DLL Name'` –
   nur System-DLLs (kein libgcc/libwinpthread).
5. Test: `tools/wine-test.sh` und `tools/wine-mouse-test.sh`, Screenshots ansehen.
6. Commit, `git push`, Tag `vX.Y.Z`, `gh release create vX.Y.Z --verify-tag --latest`
   mit ZIP und `.sha256`.
7. Kopie der Pakete (ZIP, `.sha256`, Release-Notes) nach
   `/mnt/unraid/software/Testing/Retro-Keyboard-Tester/<version>/`.
