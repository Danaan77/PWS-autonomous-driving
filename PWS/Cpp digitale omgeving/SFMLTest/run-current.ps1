
param(
    [Parameter(Mandatory=$true)]
    [string]$SourceFile
)

$vsDevCmd = "C:\Program Files (x86)\Microsoft Visual Studio\18\BuildTools\Common7\Tools\VsDevCmd.bat"

# Ga altijd naar de projectmap
Push-Location $PSScriptRoot

try {
    $sourceFull = [System.IO.Path]::GetFullPath($SourceFile)
    $targetName = [System.IO.Path]::GetFileNameWithoutExtension($SourceFile)

    $cacheFile = ".\build\CMakeCache.txt"
    $needsConfigure = !(Test-Path $cacheFile)

    # Controleer of het geselecteerde .cpp-bestand veranderd is
    if (!$needsConfigure) {
        $cacheLine = Select-String -Path $cacheFile -Pattern '^SOURCE_FILE:[^=]+=' |
                     Select-Object -First 1

        if ($cacheLine) {
            $cachedSource = $cacheLine.Line.Substring(
                $cacheLine.Line.IndexOf('=') + 1
            )

            $cachedFull = [System.IO.Path]::GetFullPath($cachedSource)

            if ($cachedFull -ine $sourceFull) {
                $needsConfigure = $true
            }
        }
        else {
            $needsConfigure = $true
        }
    }

    # Start Visual Studio compileromgeving
    $command = "`"$vsDevCmd`" -arch=x64"

    # Alleen configureren wanneer dat nodig is
    if ($needsConfigure) {
        Write-Host "CMake configureren..."

        $command += " && cmake -S . -B build -DSOURCE_FILE=`"$sourceFull`""
    }

    # Bouw het programma
    $command += " && cmake --build build --config Debug --target $targetName"

    cmd.exe /c $command

    if ($LASTEXITCODE -ne 0) {
        Write-Host "Build mislukt."
        exit $LASTEXITCODE
    }

    # Start het programma
    $exe = ".\build\Debug\$targetName.exe"

    if (!(Test-Path $exe)) {
        Write-Host "Executable niet gevonden: $exe"
        exit 1
    }

    & $exe
}
finally {
    Pop-Location
}
