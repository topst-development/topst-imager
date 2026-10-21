# VTC USB Driver Installer

- Version: 5.0.0.14
- Platform: Windows 10/11 x64
- File: `VTC Driver Installer v5.0.0.14 for win10 x64.exe`
- Authenticode status: unsigned

The build copies this installer beside `TOPST Imager.exe` under
`drivers/vtc/`. The app runs as the invoking user. Clicking the driver installation button
launches only this installer with `ShellExecuteEx` / `runas` and a UAC prompt.
Canceling that prompt leaves the app running and allows another attempt.
When replacing the installer, update its filename in
`src/driver/DriverInstaller.cpp` and confirm redistribution rights.
