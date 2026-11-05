REM Copyright (C) 2026 Telechips Inc.
REM SPDX-License-Identifier: LGPL-3.0-only

@echo off
setlocal
powershell.exe -NoProfile -ExecutionPolicy Bypass -File "%~dp0build-release.ps1" %*
exit /b %ERRORLEVEL%
