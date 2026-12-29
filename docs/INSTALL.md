# Install, update, remove

## Windows 10 and 11

1. Download `QuantState-Terminal-Setup-0.6.2.exe` from [Releases](https://github.com/sergeyrokossovsky-rgb/quantstate-terminal/releases/latest) or from [terminal.quantstate.pro/download](https://terminal.quantstate.pro/download?f=github).
2. Open it. SmartScreen warns about every program that few people have downloaded so far: choose **More info**, then **Run anyway**.
3. Press **Install**. The program goes to your own profile (`%LOCALAPPDATA%\Programs\QuantState Terminal`), administrator rights are not needed. Shortcuts appear on the desktop and in the Start menu.
4. Press **Sign in**: the browser opens QuantState, you confirm the code, and the terminal opens.

To run it without installing: `"QuantState Terminal.exe" --portable`.

## Mac

1. Download the archive for your chip. The chip is named in the Apple menu, **About This Mac**.
2. Unpack it and move **QuantState Terminal** to **Applications**.
3. Open it the first time with a right click, **Open**. On macOS 15 and newer: System Settings, Privacy & Security, **Open Anyway**.

The Mac build is in beta. Tell us what you see: [new issue](https://github.com/sergeyrokossovsky-rgb/quantstate-terminal/issues/new/choose).

## Android and iPhone

Open [terminal.quantstate.pro/app](https://terminal.quantstate.pro/app?f=github) on the phone and sign in to the same account.

- Android: the app offers to install itself, or use the browser menu, **Install app**.
- iPhone: in Safari **Share**, then **Add to Home Screen**. Notifications work from iOS 16.4 and only from the home screen.

## Check the file

The checksums are in `SHA256SUMS.txt` next to every release.

```powershell
Get-FileHash .\QuantState-Terminal-Setup-0.6.2.exe -Algorithm SHA256
```

```bash
shasum -a 256 -c SHA256SUMS.txt --ignore-missing
```

## Updates

The start window looks for a new version at every start, downloads it, checks the signature of QuantState and offers to restart. If a new version does not start, the previous one comes back by itself. Automatic updates can be switched off in Settings, Account and updates.

## Remove

- Windows: Settings, Apps, **QuantState Terminal**, Uninstall.
- Mac: move the program to the Bin.

Settings, workspaces and the trade journal remain in `%APPDATA%\QuantState\Terminal` (Mac: `~/Library/Application Support/QuantState/Terminal`) until you delete the folder.
