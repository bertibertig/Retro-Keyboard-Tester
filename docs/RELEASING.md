# Making a release

**English** | [Deutsch](RELEASING.de.md)

1. Bump the version in `win7/src/app.h` (`RKT_VERSION_W`), `win7/res/app.rc` and
   `win7/res/app.manifest`.
2. Release notes in `docs/release-notes/<version>.md`, English and German
   (same structure as the previous ones).
3. Build the package: `tools/package.sh <version>` → `dist/RetroKeyboardTester-<version>-win7-10.zip`
   + `.sha256`. Contents: `RKT7.exe`, `LIESMICH.txt` (German/English) and `layouts\`
   (example layout files).
4. Check: `i686-w64-mingw32-objdump -p win7/build/RKT7.exe | grep 'DLL Name'` –
   system DLLs only (no libgcc/libwinpthread).
5. Test: `tools/wine-test.sh` and `tools/wine-mouse-test.sh`, look at the screenshots.
6. Commit, `git push`, tag `vX.Y.Z`, `gh release create vX.Y.Z --verify-tag --latest`
   with the ZIP and `.sha256`.
7. Copy the packages (ZIP, `.sha256`, release notes) to
   `/mnt/unraid/software/Testing/Retro-Keyboard-Tester/<version>/`.
