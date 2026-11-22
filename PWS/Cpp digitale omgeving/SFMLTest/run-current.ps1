
param(
    [Parameter(Mandatory=$true)]
    [string]$SourceFile
)

$vsDevCmd = "C:\Program Files (x86)\Microsoft Visual Studio\18\BuildTools\Common7\Tools\VsDevCmd.bat"

$targetName = [System.IO.Path]::GetFileNameWithoutExtension($SourceFile)

$command = "`"$vsDevCmd`" -arch=x64 && cmake -S . -B build -DSOURCE_FILE=`"$SourceFile`" && cmake --build build --target $targetName"

cmd.exe /c $command

if ($LASTEXITCODE -ne 0) {
    Write-Host "Build mislukt."
    exit $LASTEXITCODE
}

& ".\build\Debug\$targetName.exe"
