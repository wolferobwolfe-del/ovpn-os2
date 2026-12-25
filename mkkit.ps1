# mkkit.ps1 - packs dist\ovpnos2.zip from the built files.  Run build.cmd first.
$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.IO.Compression, System.IO.Compression.FileSystem
$root = $PSScriptRoot
$zip = Join-Path $root 'dist\ovpnos2.zip'
New-Item -ItemType Directory -Force (Join-Path $root 'dist') | Out-Null
if (Test-Path $zip) { Remove-Item $zip }

$files = [ordered]@{}
function Add($name, $path) { $files[$name] = Join-Path $root $path }
Add 'openvpn.exe' 'openvpn.exe'
Add 'client.ovpn' 'client.ovpn'
Get-ChildItem "$root\testkit" -File | ForEach-Object { $files[$_.Name] = $_.FullName }
Get-ChildItem "$root\testkit\keys" -File | ForEach-Object { $files["keys/$($_.Name)"] = $_.FullName }
Add 'driver/ovpntap.os2' 'ovpntap.os2'
Add 'driver/ovpntap.nif' 'driver\ovpntap.nif'
Add 'licenses/gpl2.txt' 'openvpn\COPYRIGHT.GPL'
Add 'licenses/openvpn.txt' 'openvpn\COPYING'
Add 'licenses/mbedtls.txt' 'mbedtls\LICENSE'
Add 'licenses/lzo.txt' 'lzo\COPYING'
Add 'licenses/lz4.txt' 'lz4\LICENSE'
foreach ($f in 'README.md', 'makefile', 'build.cmd', 'mkkit.ps1') { Add "src/$f" $f }
foreach ($d in 'driver', 'os2', 'patches', 'tests') {
    Get-ChildItem "$root\$d" -File -Recurse | ForEach-Object {
        $files['src/' + $_.FullName.Substring($root.Length + 1).Replace('\', '/')] = $_.FullName }
}

$text = '.txt', '.cmd', '.cfg', '.ovpn', '.nif', '.crt', '.key', '.md', '.c', '.h', '.asm', '.ps1', ''
$latin1 = [Text.Encoding]::GetEncoding(28591)       # keeps every byte
$out = [IO.Compression.ZipFile]::Open($zip, 'Create')
try {
    foreach ($name in $files.Keys) {
        $bytes = [IO.File]::ReadAllBytes($files[$name])
        if ($text -contains [IO.Path]::GetExtension($name).ToLower()) {
            $s = $latin1.GetString($bytes).Replace("`r`n", "`n").Replace("`n", "`r`n")
            $bytes = $latin1.GetBytes($s)
        }
        $e = $out.CreateEntry($name)                # "/" separators, which OS/2 unzip needs
        $s = $e.Open(); $s.Write($bytes, 0, $bytes.Length); $s.Dispose()
    }
} finally { $out.Dispose() }
Get-Item $zip | Select-Object Name, Length
