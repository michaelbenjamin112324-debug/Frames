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

### The first time

If this folder already belongs to a repository (it has a hidden `.git` folder), do steps 1 to 3 and go on with "Every time after that".

1. Install [GitHub Desktop](https://desktop.github.com). It brings Git and Git LFS with it. Sign in with your GitHub account.
2. To keep your email address out of the history: on GitHub, **Settings > Emails > Keep my email addresses private**. Then in GitHub Desktop, **File > Options > Git**, choose the address that ends in `noreply.github.com`.
3. **File > Add local repository**, and choose the folder that holds `Frames.uproject`.
4. It says this is not a repository yet. Click **create a repository**. Leave "Initialize with a README" off, and set Git ignore and License to **None**. The project has its own.
5. Look at the list of changes before you go on:
   - About 1250 files, 445 MB. Much more means something is wrong.
   - There must be nothing from `Binaries`, `Intermediate`, `Saved` or `References`.
   - Open `.gitattributes`. It must still mention `lfs`. If it does not, copy the text of `Docs/notes/gitattributes.txt` into it.
6. Type a summary, such as `Frames with four slum maps`, and click **Commit to main**.
7. Click **Publish repository**. Leave **Keep this code private** on.
8. On github.com, open any `.uasset` file. It should say "Stored with Git LFS".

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
