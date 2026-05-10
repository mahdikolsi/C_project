# -------------------------------------------------
# hash_main.ps1 – compute SHA-256 of main.c → file.tmp
# -------------------------------------------------
# Enforce strict mode (similar to set -euo pipefail in Bash)
Set-StrictMode -Version Latest

$Source = "main.c"
$Dest   = "file.tmp"

# Verify the source file exists
if (-not (Test-Path $Source)) {
    Write-Error "Error: $Source not found"
    exit 1
}

# Compute the SHA-256 hash using PowerShell's built‑in cmdlet
$hashObj = Get-FileHash -Path $Source -Algorithm SHA256

# $hashObj.Hash contains only the 64‑character hexadecimal string
# Write it to the destination file without an additional newline
$hashObj.Hash | Set-Content -Path $Dest -NoNewline

# Show the result (optional, for verification)
Write-Host "Hash stored in $Dest`:"
Get-Content $Dest
