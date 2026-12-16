$ErrorActionPreference = 'Stop'
Push-Location $PSScriptRoot
try {
    foreach ($lib in @('kernel32','shell32')) {
        & lld-link /lib "/def:$lib.def" /machine:x64 "/out:$lib.lib"
        if ($LASTEXITCODE -ne 0) { throw "Import library build failed: $lib" }
    }
    & clang --target=x86_64-pc-windows-msvc -c patch.c -o patch.obj -O2 -ffreestanding -fno-builtin -fno-stack-protector -funwind-tables -Wall -Wextra -Werror
    if ($LASTEXITCODE -ne 0) { throw 'Compilation failed' }
    & lld-link /dll /noentry /nodefaultlib /machine:x64 /out:SHiFTOSFCompatibility.dll patch.obj kernel32.lib shell32.lib /dynamicbase /nxcompat /timestamp:0
    if ($LASTEXITCODE -ne 0) { throw 'Link failed' }
    Get-FileHash .\SHiFTOSFCompatibility.dll -Algorithm SHA256
} finally { Pop-Location }
