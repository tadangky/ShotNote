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

function Show-Usage {
    @'
Usage: scripts\app.cmd <command>

  build              Configure and compile into build\ (default)
                     Closes the running app; it asks about an unsaved image first
  run [options]      Start the app, building it first if needed
                     Options go to the app: --region, --screen
  test               Build and run the tests
  package            Build and create a standalone copy in dist\
  installer          Build and create dist\ShotNote-Setup-<version>.exe
                     Needs Inno Setup 6
  clean              Delete build\ and dist\

Environment:
  QT_DIR             Qt kit, e.g. C:\Qt\6.12.0\mingw_64 (default: newest in C:\Qt)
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
        $found = Get-Newest "C:\Qt\6.*\$kit"
        if ($found) { return $found.FullName }
    }
    throw 'Qt 6 was not found in C:\Qt. Set QT_DIR to the kit folder. For an MSVC kit, use a Developer PowerShell.'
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
            throw "$tool was not found. Install it with the Qt Maintenance Tool or add it to PATH."
        }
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
        'build' { Initialize-Environment; Invoke-Build }
        'run' {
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
