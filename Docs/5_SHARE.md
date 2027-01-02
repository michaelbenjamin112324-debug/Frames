# 5. Share

## The game

1. `Tools\frames package` packs the finished game into `Saved/Package/Windows`.
2. Zip that folder. Whoever gets it starts `Frames.exe`; Unreal is not needed.

## Shorts

1. `Tools\frames film HighWire -Eyes` makes the pictures.
2. Finished shorts, covers and the texts to post are in `Devlog/1 Finished shorts`, next to this project on Mike's PC.
3. How they did: [REELS.md](REELS.md).

## GitHub

`.gitignore` and `.gitattributes` are ready: they leave out everything Unreal makes by itself, and send the big files to Git LFS, GitHub's storage for large files.

### Once on a new PC

1. Install [GitHub Desktop](https://desktop.github.com). It brings Git and Git LFS with it. Sign in with your GitHub account.
2. **File > Add local repository**, and choose the folder that holds `Frames.uproject`.
3. Look at the list of changes before you commit:
   - There must be nothing from `Binaries`, `Intermediate`, `Saved`, `References` or `Mannequins`.
   - Open `.gitattributes`. It must still mention `lfs`. If it does not, copy the text of `Docs/notes/gitattributes.txt` into it.
4. Go on with "Every time after that". Afterwards open any `.uasset` file on github.com: it should say "Stored with Git LFS".

### Every time after that

1. `Tools\frames compile`, then `check` and `play` for each map you changed.
2. In GitHub Desktop, read the list of changes, write one line about them, **Commit to main**, then **Push origin**.

One map or one fix per commit. Unreal files cannot be merged: if two people change the same map at once, one of them loses their work, so agree on who has which map.

### Before you make it public

- **Your Windows folder name** is stored inside many texture files (`C:/Users/<name>/...`). Unreal writes it there on import. It is no password, but everyone could read it.
- **The Android token.** Unreal's AndroidFileServer plugin writes a `SecurityToken` into `Config/DefaultEngine.ini` at every start. It is switched off in `Frames.uproject` for that reason. If you ever switch it on, do not commit that section.
- **A licence.** Without a LICENSE file others may look at your work but not use it. Decide what you want before you add one.
- **Other people's work** in here may be shared as long as its licence files stay: Jolt Physics (MIT), MakeHuman's body (CC0), CrystalRecoil (MIT) and the fonts (OFL, Apache). `Content/Licences/Licences.txt` lists them.

### Space

GitHub's free plan includes 10 GB of LFS storage and 10 GB of downloads a month ([GitHub's page](https://docs.github.com/en/billing/reference/product-usage-included)). Every new version of a map or texture counts again, and so does every download.
