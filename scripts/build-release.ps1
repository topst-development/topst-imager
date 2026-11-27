# Copyright (C) 2026 Telechips Inc.
# SPDX-License-Identifier: LGPL-3.0-only

param(
    [string]$QtBinDirectory = "C:\Qt\6.12.0\mingw_64\bin",
    [string]$ToolchainBinDirectory = "C:\Qt\Tools\mingw1310_64\bin",
    [string]$CMakePath = "C:\Qt\Tools\CMake_64\bin\cmake.exe",
    [string]$Generator = "MinGW Makefiles",
    [string]$InnoSetupPath = "",
    [switch]$SkipInstaller
)

$ErrorActionPreference = "Stop"

$projectRoot = Split-Path -Parent $PSScriptRoot
$buildDirectory = Join-Path $projectRoot "build\release"
$distDirectory = Join-Path $projectRoot "dist"
$releaseDirectory = Join-Path $projectRoot "release"
$windeployQt = Join-Path $QtBinDirectory "windeployqt.exe"
$cmakeLists = Get-Content -LiteralPath (Join-Path $projectRoot "CMakeLists.txt") -Raw

if ($cmakeLists -notmatch 'project\(TopstImager VERSION ([0-9]+\.[0-9]+\.[0-9]+)') {
    throw "Cannot find the application version in CMakeLists.txt."
}
$appNumericVersion = $Matches[1]
$versionSuffix = ""
if ($cmakeLists -match 'set\(TOPST_VERSION_SUFFIX "([^"]*)"\)') {
    $versionSuffix = $Matches[1]
}
$appVersion = "$appNumericVersion$versionSuffix"

foreach ($requiredTool in @($CMakePath, $windeployQt)) {
    if (-not (Test-Path -LiteralPath $requiredTool)) {
        throw "Required build tool not found: $requiredTool"
    }
}

$originalPath = $env:Path
try {
    $env:Path = "$QtBinDirectory;$ToolchainBinDirectory;$env:Path"

    & $CMakePath -S $projectRoot -B $buildDirectory `
        -G $Generator `
        "-DCMAKE_BUILD_TYPE=Release" `
        "-DBUILD_TESTING=OFF" `
        "-DTOPST_ENABLE_DEVELOPER_OPTIONS=OFF" `
        "-DCMAKE_PREFIX_PATH=$(Split-Path -Parent $QtBinDirectory)"
    if ($LASTEXITCODE -ne 0) {
        throw "CMake configure failed with exit code $LASTEXITCODE."
    }

    & $CMakePath --build $buildDirectory --parallel
    if ($LASTEXITCODE -ne 0) {
        throw "Release build failed with exit code $LASTEXITCODE."
    }

    if (Test-Path -LiteralPath $distDirectory) {
        Remove-Item -LiteralPath $distDirectory -Recurse -Force
    }
    & $CMakePath --install $buildDirectory --prefix $distDirectory
    if ($LASTEXITCODE -ne 0) {
        throw "Installing release files failed with exit code $LASTEXITCODE."
    }

    $mainExecutable = Join-Path $distDirectory "TOPST Imager.exe"
    & $windeployQt `
        --release `
        --qmldir (Join-Path $projectRoot "qml") `
        --no-translations `
        --no-opengl-sw `
        --no-system-d3d-compiler `
        --skip-plugin-types qmltooling,generic `
        --no-quickcontrols2fluentwinui3 `
        --no-quickcontrols2fluentwinui3styleimpl `
        --no-quickcontrols2fusion `
        --no-quickcontrols2fusionstyleimpl `
        --no-quickcontrols2imagine `
        --no-quickcontrols2imaginestyleimpl `
        --no-quickcontrols2material `
        --no-quickcontrols2materialstyleimpl `
        --no-quickcontrols2native `
        --no-quickcontrols2universal `
        --no-quickcontrols2universalstyleimpl `
        --no-quickcontrols2windows `
        --no-quickcontrols2windowsstyleimpl `
        --no-quicknativestyle `
        --compiler-runtime `
        $mainExecutable
    if ($LASTEXITCODE -ne 0) {
        throw "Qt runtime deployment failed with exit code $LASTEXITCODE."
    }

    $qmlToolingDirectory = Join-Path $distDirectory "qmltooling"
    if (Test-Path -LiteralPath $qmlToolingDirectory) {
        Remove-Item -LiteralPath $qmlToolingDirectory -Recurse -Force
    }

    # The application imports QtQuick.Controls.Basic explicitly. windeployqt's
    # QML scanner deploys every available Controls style, so remove the styles
    # that cannot be selected by this application.
    $unusedControlStyles = @(
        "FluentWinUI3",
        "Fusion",
        "Imagine",
        "Material",
        "Native",
        "Universal",
        "Windows"
    )
    foreach ($style in $unusedControlStyles) {
        $styleDirectory = Join-Path $distDirectory "qml\QtQuick\Controls\$style"
        if (Test-Path -LiteralPath $styleDirectory) {
            Remove-Item -LiteralPath $styleDirectory -Recurse -Force
        }
    }

    $requiredRuntimePaths = @(
        $mainExecutable,
        (Join-Path $distDirectory "TopstFwdnPty.exe"),
        (Join-Path $distDirectory "tools\fwdn_d3\fwdn_d3.exe"),
        (Join-Path $distDirectory "tools\fwdn_d3\VtcUsbPort.dll"),
        (Join-Path $distDirectory "tools\fwdn_d3\boot-firmware\fwdn.json"),
        (Join-Path $distDirectory "tools\fwdn_d3\boot-firmware\boot.single.json"),
        (Join-Path $distDirectory "tools\fwdn_ai\fwdn_ai.exe"),
        (Join-Path $distDirectory "tools\fwdn_ai\boot-firmware\tcc750x_fwdn.json"),
        (Join-Path $distDirectory "tools\fwdn_ai\boot-firmware\tcc750x_boot.json"),
        (Join-Path $distDirectory "tools\fwdn_vcp\fwdn_vcp.exe"),
        (Join-Path $distDirectory "tools\fwdn_vcp\VtcUsbPort.dll"),
        (Join-Path $distDirectory "tools\fwdn_vcp\vcp_fwdn.rom"),
        (Join-Path $distDirectory "Qt6Core.dll"),
        (Join-Path $distDirectory "Qt6Gui.dll"),
        (Join-Path $distDirectory "Qt6Qml.dll"),
        (Join-Path $distDirectory "Qt6Quick.dll"),
        (Join-Path $distDirectory "Qt6QuickControls2Basic.dll"),
        (Join-Path $distDirectory "platforms\qwindows.dll"),
        (Join-Path $distDirectory "qml\QtQuick\Controls\Basic")
    )
    foreach ($requiredRuntimePath in $requiredRuntimePaths) {
        if (-not (Test-Path -LiteralPath $requiredRuntimePath)) {
            throw "Required runtime component is missing: $requiredRuntimePath"
        }
    }

    New-Item -ItemType Directory -Path $releaseDirectory -Force | Out-Null
    $portableArchive = Join-Path $releaseDirectory `
        "TOPST-Imager-$appVersion-Windows-x64.zip"
    if (Test-Path -LiteralPath $portableArchive) {
        Remove-Item -LiteralPath $portableArchive -Force
    }
    Compress-Archive -Path (Join-Path $distDirectory "*") `
        -DestinationPath $portableArchive -CompressionLevel Optimal

    $releaseFiles = @($portableArchive)
    if (-not $SkipInstaller) {
        if (-not $InnoSetupPath) {
            $innoSetupCommand = Get-Command ISCC.exe -ErrorAction SilentlyContinue
            if ($innoSetupCommand) {
                $InnoSetupPath = $innoSetupCommand.Source
            } else {
                foreach ($candidate in @(
                    "$env:LOCALAPPDATA\Programs\Inno Setup 7\ISCC.exe",
                    "C:\Program Files\Inno Setup 7\ISCC.exe",
                    "C:\Program Files (x86)\Inno Setup 7\ISCC.exe"
                )) {
                    if (Test-Path -LiteralPath $candidate) {
                        $InnoSetupPath = $candidate
                        break
                    }
                }
            }
        }
        if (-not $InnoSetupPath -or -not (Test-Path -LiteralPath $InnoSetupPath)) {
            throw "Inno Setup 7 ISCC.exe was not found. Install Inno Setup 7 or pass -InnoSetupPath. The dist directory and portable ZIP were created successfully."
        }

        $installerBaseName = "TOPST-Imager-$appVersion-Windows-x64-Setup"
        $installerOutput = Join-Path $releaseDirectory "$installerBaseName.exe"
        if (Test-Path -LiteralPath $installerOutput) {
            Remove-Item -LiteralPath $installerOutput -Force
        }
        & $InnoSetupPath `
            "/Qp" `
            "/DAppVersion=$appVersion" `
            "/DAppNumericVersion=$appNumericVersion" `
            "/DInstallerBaseName=$installerBaseName" `
            "/DDistDir=$distDirectory" `
            "/DOutputDir=$releaseDirectory" `
            "/DIconFile=$(Join-Path $projectRoot 'images\topstlogo.ico')" `
            "/DLicenseFile=$(Join-Path $projectRoot 'installer\EULA.txt')" `
            "/DInstallerAssetsDir=$(Join-Path $projectRoot 'installer\assets')" `
            (Join-Path $projectRoot "installer\TopstImager.iss")
        if ($LASTEXITCODE -ne 0) {
            throw "Installer creation failed with exit code $LASTEXITCODE."
        }
        $releaseFiles += $installerOutput
    }

    $checksumFile = Join-Path $releaseDirectory "SHA256SUMS.txt"
    $checksumLines = foreach ($file in $releaseFiles) {
        $hash = Get-FileHash -LiteralPath $file -Algorithm SHA256
        "{0}  {1}" -f $hash.Hash.ToLowerInvariant(), (Split-Path -Leaf $file)
    }
    [IO.File]::WriteAllLines($checksumFile, $checksumLines,
        [Text.UTF8Encoding]::new($false))

    Write-Host "Release created: $releaseDirectory"
    $releaseFiles + $checksumFile | ForEach-Object { Write-Host " - $_" }
} finally {
    $env:Path = $originalPath
}
