# RiffGrab

A VST3 plugin for FL Studio. Paste a YouTube link, convert it to WAV or MP3, then drag the file straight into your project. Black and white UI with a guitar and music note logo.

RiffGrab doesn't touch your audio. It passes sound straight through, so you can load it on any mixer insert.

## Step 1: Make the installer (RiffGrab-Setup.exe)

The plugin has to be compiled once, and this is the only technical part. Pick one way.

### Option A: In the cloud (nothing to install on your PC)

1. Make a free account at https://github.com and create a new repository.
2. Upload everything from this folder into it (drag the contents into the "Add file > Upload files" page, including the `.github` folder). Commit.
3. Open the repository's **Actions** tab, choose **Build installer**, then press **Run workflow**.
4. After about 10 minutes, open the finished run and download **RiffGrab-Setup** under Artifacts. Unzip it to get `RiffGrab-Setup.exe`.

### Option B: On your PC

Install these once:

- Visual Studio 2022 Community (free). Tick "Desktop development with C++".
- CMake (https://cmake.org/download/). Choose "Add CMake to the system PATH".
- Git (https://git-scm.com/download/win)
- Inno Setup 6 (https://jrsoftware.org/isdl.php)

Then double-click `build-installer.bat`. When it finishes, your installer is at `installer\Output\RiffGrab-Setup.exe`.

## Step 2: Run the installer

1. Double-click `RiffGrab-Setup.exe`. Windows may show "Windows protected your PC" because the installer isn't code-signed. Choose **More info**, then **Run anyway**.
2. Tick what you want:
   - **Install VST3 plug-in** (this is the one FL Studio uses)
   - **Download yt-dlp and ffmpeg** (needed for converting; Setup downloads them for you)
   - **Install standalone app** (optional)
3. Pick the VST3 folder. Keep the default (`C:\Program Files\Common Files\VST3`) and FL Studio finds it automatically.
4. Press Install. Setup copies the plugin and downloads the tools.

## Step 3: Use it in FL Studio

1. Open FL Studio, go to Options > Manage plugins, then press **Find installed plugins**.
2. Load RiffGrab on a mixer insert (it shows up under your installed effects).
3. Copy a YouTube link in your browser, open RiffGrab, and press **Paste**. It also fills in automatically if a YouTube link is already on your clipboard when the window opens.
4. Choose MP3 or WAV, then press **Convert**.
5. When it's done, drag the file card into the playlist, channel rack, or Edison.

Files are saved to `Documents\RiffGrab` unless you press **Change folder**.

## Troubleshooting

- **Conversion fails or mentions YouTube:** press **Update yt-dlp**. YouTube changes often, and yt-dlp needs regular updates.
- **Ctrl+V doesn't work in the link box:** FL Studio sometimes keeps keyboard shortcuts for itself. Use the **Paste** button.
- **Dragging into the project does nothing:** press **Open folder** and drag the file from Explorer instead.
- **Plugin doesn't show up:** if you chose a different VST3 folder during setup, add it in FL Studio under Options > File settings, then rescan.
- **Setup couldn't download the tools:** you can still finish the install. Copy `yt-dlp.exe` and `ffmpeg.exe` into `C:\ProgramData\RiffGrab\tools` yourself.

## Notes

- RiffGrab is VST3 only. There's no old-style VST2 version, because Steinberg no longer licenses the VST2 SDK. FL Studio supports VST3.
- Only convert audio you own, that is licensed for reuse, or that you otherwise have the right to use. Downloading from YouTube can go against YouTube's Terms of Service.
- The logo is drawn in code (`drawLogo` in `Source/PluginEditor.cpp`), so you can adjust it there.
- Uninstall from Windows Settings > Apps. It removes the plugin and the downloaded tools.
