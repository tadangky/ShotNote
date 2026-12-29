# Builds and runs the app on Windows. Run "scripts\app.cmd help" for usage.
# Environment: QT_DIR = Qt kit folder, BUILD_TYPE = Release (default) or Debug.
# Plain $args: a param() block would treat --region as a script parameter.
$ErrorActionPreference = 'Stop'

$command = if ($args.Count -gt 0) { [string]$args[0] } else { 'build' }
$appArgs = @($args | Select-Object -Skip 1)

$root = Split-Path -Parent $PSScriptRoot
$build = Join-Path $root 'build'
$dist = Join-Path $root 'dist'
$exe = Join-Path $build 'shotnote.exe'
$qtRoot = if ($env:QT_ROOT) { $env:QT_ROOT.TrimEnd('\') } else { 'C:\Qt' }

# What "setup" downloads. aqtinstall 3.3.0 cannot install Qt 6.11 or newer on Windows.
$qtVersion = '6.10.3'
$aqtUrl = 'https://github.com/miurahr/aqtinstall/releases/download/v3.3.0/aqt_x64.exe'
$aqtHash = '4f74d4c95c464d238d7e17ec2d9b7f22a7c333f0f5270a62584e2b47fc765150'

function Show-Usage {
    @'
Usage: scripts\app.cmd <command>

  setup              Download what the build needs and is missing: Qt, MinGW,
                     CMake and Ninja. Needs no Qt account
  build              Configure and compile into build\ (default)
                     Closes the running app; it asks about an unsaved image first
  run [options]      Start the app, building it first if needed
                     Options go to the app: --region, --screen, --quit
                     Stops if another copy is running, such as the installed one
  test               Build and run the tests
  package            Build and create a standalone copy in dist\
  installer          Build and create dist\ShotNote-Setup-<version>.exe
                     Needs Inno Setup 6
  clean              Delete build\ and dist\

Environment:
  QT_DIR             Qt kit, e.g. C:\Qt\6.12.0\mingw_64 (default: newest in QT_ROOT)
  QT_ROOT            Folder with the Qt kits and tools (default: C:\Qt)
  BUILD_TYPE         Release (default) or Debug
'@
}

function Get-Newest($pattern) {
    Get-Item $pattern -ErrorAction SilentlyContinue |
        Sort-Object { [version](($_.FullName -replace '^.*\\(\d+\.\d+\.\d+)\\.*$', '$1') -replace '^\D.*$', '0.0') }, Name |
        Select-Object -Last 1
}

function Add-ToPath($folder) {
    if ($folder) { $env:PATH = "$folder;$env:PATH" }
}

function Find-Qt {
    if ($env:QT_DIR) {
        if (-not (Test-Path (Join-Path $env:QT_DIR 'lib\cmake\Qt6'))) {
            throw "QT_DIR is not a Qt 6 kit: $env:QT_DIR"
        }
        return (Resolve-Path $env:QT_DIR).Path
    }
    $kits = if (Get-Command cl.exe -ErrorAction SilentlyContinue) { 'msvc*_64', 'mingw_64' } else { 'mingw_64' }
    foreach ($kit in $kits) {
        $found = Get-Newest "$qtRoot\6.*\$kit"
        if ($found) { return $found.FullName }
    }
    throw "Qt 6 was not found in $qtRoot. Run 'scripts\app.cmd setup' to download it, or set QT_DIR to the kit folder. For an MSVC kit, use a Developer PowerShell."
}

# Changes PATH for this process only.
function Initialize-Environment {
    $script:qt = Find-Qt
    $tools = Join-Path (Split-Path (Split-Path $qt)) 'Tools'
    if (-not (Get-Command ninja.exe -ErrorAction SilentlyContinue)) { Add-ToPath "$tools\Ninja" }
    if (-not (Get-Command cmake.exe -ErrorAction SilentlyContinue)) { Add-ToPath "$tools\CMake_64\bin" }
    if ((Split-Path -Leaf $qt) -like 'mingw*') {
        $compiler = Get-Item "$tools\mingw*_64" -ErrorAction SilentlyContinue |
            Sort-Object { [int]($_.Name -replace '\D*(\d+)_64$', '$1') } | Select-Object -Last 1
        if ($compiler) {
            Add-ToPath "$($compiler.FullName)\bin"
            $env:CC = 'gcc'
            $env:CXX = 'g++'
        }
    } elseif (-not (Get-Command cl.exe -ErrorAction SilentlyContinue)) {
        throw 'An MSVC kit needs cl.exe. Run this from a Developer PowerShell for Visual Studio.'
    }
    Add-ToPath "$qt\bin"
    foreach ($tool in 'cmake.exe', 'ninja.exe') {
        if (-not (Get-Command $tool -ErrorAction SilentlyContinue)) {
            throw "$tool was not found. Run 'scripts\app.cmd setup' to download it, or add it to PATH."
        }
    }
}

# False for a kit whose download was interrupted.
function Test-Kit($folder) {
    foreach ($module in 'Qt6Widgets', 'Qt6LinguistTools') {
        if (-not (Test-Path "$folder\lib\cmake\$module\${module}Config.cmake")) { return $false }
    }
    return $true
}

# Downloads with aqtinstall, an open source installer for the official Qt packages.
function Install-Dependencies {
    $wanted = @()
    if (-not (Get-Item "$qtRoot\6.*\mingw_64" -ErrorAction SilentlyContinue | Where-Object { Test-Kit $_.FullName })) {
        $wanted += @{ Name = "Qt $qtVersion"; Arguments = 'install-qt', 'windows', 'desktop', $qtVersion, 'win64_mingw' }
    }
    if (-not (Test-Path "$qtRoot\Tools\mingw*_64\bin\g++.exe")) {
        $wanted += @{ Name = 'MinGW 13.1'; Arguments = 'install-tool', 'windows', 'desktop', 'tools_mingw1310', 'qt.tools.win64_mingw1310' }
    }
    if (-not (Get-Command cmake.exe -ErrorAction SilentlyContinue) -and -not (Test-Path "$qtRoot\Tools\CMake_64\bin\cmake.exe")) {
        $wanted += @{ Name = 'CMake'; Arguments = 'install-tool', 'windows', 'desktop', 'tools_cmake', 'qt.tools.cmake' }
    }
    if (-not (Get-Command ninja.exe -ErrorAction SilentlyContinue) -and -not (Test-Path "$qtRoot\Tools\Ninja\ninja.exe")) {
        $wanted += @{ Name = 'Ninja'; Arguments = 'install-tool', 'windows', 'desktop', 'tools_ninja', 'qt.tools.ninja' }
    }
    if ($wanted.Count -gt 0) {
        Write-Host "Downloading to ${qtRoot}: $(($wanted | ForEach-Object { $_.Name }) -join ', ')"
        New-Item -ItemType Directory -Force $qtRoot | Out-Null
        $temp = Join-Path ([IO.Path]::GetTempPath()) "shotnote-setup-$([guid]::NewGuid().ToString('N'))"
        New-Item -ItemType Directory $temp | Out-Null
        Push-Location $temp # aqt writes its log to the current folder
        try {
            $aqt = Join-Path $temp 'aqt.exe'
            [Net.ServicePointManager]::SecurityProtocol = [Net.SecurityProtocolType]::Tls12
            $ProgressPreference = 'SilentlyContinue' # drawing it makes the download much slower
            Invoke-WebRequest $aqtUrl -OutFile $aqt -UseBasicParsing
            if ((Get-FileHash $aqt -Algorithm SHA256).Hash -ne $aqtHash) { throw "The checksum of $aqtUrl does not match." }
            foreach ($item in $wanted) {
                Write-Host "== $($item.Name)"
                Invoke-Native $aqt ($item.Arguments + @('-O', $qtRoot))
            }
        } finally {
            Pop-Location
            Remove-Item $temp -Recurse -Force -ErrorAction SilentlyContinue
        }
    }
    Initialize-Environment
    Write-Host "Ready to build with Qt: $qt"
    try { Find-InnoSetup | Out-Null } catch {
        Write-Host 'Only the installer command also needs Inno Setup 6: https://jrsoftware.org/isdl.php'
    }
}

function Invoke-Native($file, [string[]]$arguments) {
    & $file @arguments
    if ($LASTEXITCODE -ne 0) { throw "$file failed with exit code $LASTEXITCODE" }
}

function Get-RunningApp($folder) {
    Get-Process shotnote -ErrorAction SilentlyContinue |
        Where-Object { $_.Path -and $_.Path.StartsWith("$folder\", 'OrdinalIgnoreCase') }
}

# Only one copy runs at a time: a second one hands over to it, so the new build would not be seen.
function Assert-NoOtherApp {
    if ($appArgs | Where-Object { $_ -in '--quit', '-h', '-?', '--help', '--help-all', '-v', '--version' }) { return }
    $other = Get-Process shotnote -ErrorAction SilentlyContinue |
        Where-Object { $_.Path -and $_.Path -ne $exe } | Select-Object -First 1
    if ($other) {
        throw "Another copy of the app is running, so this build would not start:`n  $($other.Path)`nQuit it with File > Quit or: scripts\app.cmd run --quit"
    }
}

function Wait-AppClosed($folder, $seconds) {
    $deadline = (Get-Date).AddSeconds($seconds)
    while ((Get-RunningApp $folder) -and (Get-Date) -lt $deadline) { Start-Sleep -Milliseconds 200 }
}

# Lets the app quit by itself, so it can ask about an unsaved image.
function Close-App($folder) {
    if (-not (Get-RunningApp $folder)) { return }
    Write-Host 'Closing the running app. If it asks about an unsaved image, answer there.'
    Start-Process $exe -ArgumentList '--quit' -Wait
    Wait-AppClosed $folder 15
    if (-not (Get-RunningApp $folder)) { return }
    $answer = Read-Host 'The app is still open. Force it to close and lose the unsaved image? [y/N]'
    $running = Get-RunningApp $folder
    if ($running -and $answer -eq 'y') {
        $running | Stop-Process -Force
        Wait-AppClosed $folder 10
    }
}

# Windows locks a running exe.
function Assert-NotRunning($folder) {
    if (Get-RunningApp $folder) { throw "The app is running from $folder. Quit it with File > Quit or shotnote.exe --quit, then try again." }
    # Any other program there locks the Qt files too, such as a copy built under an older name.
    $other = Get-Process | Where-Object { $_.Path -and $_.Path.StartsWith("$folder\", 'OrdinalIgnoreCase') } | Select-Object -First 1
    if ($other) { throw "Another program is running from ${folder}:`n  $($other.Path) (process $($other.Id))`nQuit it, then try again." }
}

function Invoke-Build {
    Close-App $build
    Assert-NotRunning $build
    $type = if ($env:BUILD_TYPE) { $env:BUILD_TYPE } else { 'Release' }
    Write-Host "Qt: $qt ($type)"
    Invoke-Native 'cmake' @('-S', $root, '-B', $build, '-G', 'Ninja',
        "-DCMAKE_BUILD_TYPE=$type", "-DCMAKE_PREFIX_PATH=$($qt -replace '\\', '/')")
    Invoke-Native 'cmake' @('--build', $build)
}

function Find-InnoSetup {
    $found = Get-Command ISCC.exe -ErrorAction SilentlyContinue
    if ($found) { return $found.Source }
    foreach ($folder in ${env:ProgramFiles(x86)}, $env:ProgramFiles, "$env:LOCALAPPDATA\Programs") {
        $path = Join-Path $folder 'Inno Setup 6\ISCC.exe'
        if (Test-Path $path) { return $path }
    }
    throw 'Inno Setup 6 was not found. Install it from https://jrsoftware.org/isdl.php or add ISCC.exe to PATH.'
}

function Get-AppVersion {
    $text = [IO.File]::ReadAllText((Join-Path $root 'CMakeLists.txt'))
    if ($text -notmatch 'project\(shotnote VERSION (\d+\.\d+\.\d+)') { throw 'No version was found in CMakeLists.txt.' }
    return $Matches[1]
}

function New-Installer {
    if ($env:BUILD_TYPE -and $env:BUILD_TYPE -ne 'Release') { throw 'The installer needs a Release build. Unset BUILD_TYPE.' }
    # Checked before the build, which takes longer.
    $iscc = Find-InnoSetup
    $version = Get-AppVersion
    Initialize-Environment
    Invoke-Build
    # A new folder every time: dist may hold files of older builds.
    $stage = Join-Path $build 'stage'
    if (Test-Path $stage) { Remove-Item $stage -Recurse -Force }
    Invoke-Native 'cmake' @('--install', $build, '--prefix', $stage)
    Invoke-Native $iscc @('/Q', "/DAppVersion=$version", "/DStageDir=$stage", "/DOutputDir=$dist",
        (Join-Path $root 'installer\shotnote.iss'))
    $setup = Get-Item (Join-Path $dist "ShotNote-Setup-$version.exe")
    Write-Host ('Installer: {0} ({1:N1} MB)' -f $setup.FullName, ($setup.Length / 1MB))
}

try {
    switch ($command) {
        'setup' { Install-Dependencies }
        'build' { Initialize-Environment; Invoke-Build }
        'run' {
            Assert-NoOtherApp
            Initialize-Environment
            if (-not (Test-Path $exe)) { Invoke-Build }
            $start = @{ FilePath = $exe }
            if ($appArgs.Count -gt 0) { $start.ArgumentList = $appArgs }
            Start-Process @start
        }
        'test' {
            Initialize-Environment
            Invoke-Build
            Invoke-Native 'ctest' @('--test-dir', $build, '--output-on-failure')
        }
        'package' {
            Initialize-Environment
            Invoke-Build
            Close-App $dist
            Assert-NotRunning $dist
            Invoke-Native 'cmake' @('--install', $build, '--prefix', $dist)
            Write-Host "Package: $dist\bin\shotnote.exe"
        }
        'installer' { New-Installer }
        'clean' {
            foreach ($folder in $build, $dist) {
                Assert-NotRunning $folder
                if (Test-Path $folder) { Remove-Item $folder -Recurse -Force }
            }
        }
        { $_ -in 'help', '-h', '--help' } { Show-Usage }
        default { Show-Usage; throw "Unknown command: $command" }
    }
} catch {
    Write-Host "Error: $($_.Exception.Message)" -ForegroundColor Red
    exit 1
}
exit 0
