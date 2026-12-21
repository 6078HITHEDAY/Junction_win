param([switch]$Installer)
$ErrorActionPreference = 'Stop'
Push-Location $PSScriptRoot
try {
    New-Item -Type Directory -Force publish/win32,../build/native | Out-Null
    $flags = @('-std=c++20','-O2','-Wall','-Wextra','-DUNICODE','-D_UNICODE','-DNOMINMAX','-municode','-static','-s')
    $libs = @('-lwinhttp','-lshlwapi','-lole32','-luuid','-lshell32')
    windres -I resources resources/Junction.rc -o ../build/native/Junction.o
    if ($LASTEXITCODE) { throw 'Resource compilation failed' }
    g++ @flags -c src/browser.cpp -o ../build/native/browser.o
    if ($LASTEXITCODE) { throw 'Browser compilation failed' }
    g++ @flags Tests/browser.cpp ../build/native/browser.o @libs -o ../build/native/tests.exe
    if ($LASTEXITCODE) { throw 'Test compilation failed' }
    & ../build/native/tests.exe
    if ($LASTEXITCODE) { throw 'Browser checks failed' }
    g++ @flags -mwindows src/main.cpp src/renderer.cpp ../build/native/browser.o ../build/native/Junction.o @libs -ld2d1 -ldwrite -lwindowscodecs -ldwmapi -lcomctl32 -lgdi32 -lshcore -o publish/win32/Junction.exe
    if ($LASTEXITCODE) { throw 'Client compilation failed' }
    if ($Installer) {
        $compiler = @('../build/inno/ISCC.exe',"$([Environment]::GetFolderPath('ProgramFilesX86'))\Inno Setup 6\ISCC.exe",'ISCC.exe') |
            Where-Object { Get-Command $_ -ErrorAction SilentlyContinue } | Select-Object -First 1
        if (!$compiler) { throw 'Inno Setup 6 is required' }
        & $compiler /Qp Junction.iss
        if ($LASTEXITCODE) { throw 'Installer compilation failed' }
    }
} finally {
    Pop-Location
}
