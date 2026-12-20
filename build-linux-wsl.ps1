<#
.SYNOPSIS
	Builds Canary for Linux inside WSL from the current Windows directory, streaming the build output.

.DESCRIPTION
	Syncs the source directory into the WSL filesystem (building from /mnt/c is slow), then runs
	the CMake preset workflow there. Requires the one-time WSL setup (packages + vcpkg in ~/vcpkg).
	Each successful build increases the last number in version.txt.

.EXAMPLE
	.\build-linux-wsl.ps1
	.\build-linux-wsl.ps1 -Preset linux-debug
	.\build-linux-wsl.ps1 -Source C:\path\to\canary -Distro Ubuntu-24.04
#>
[CmdletBinding()]
param(
	[string]$Source = (Get-Location).Path,
	[string]$Preset = 'linux-release',
	[string]$Target = 'canary',
	[string]$Distro = '',
	# Destination inside WSL; defaults to ~/<source folder name>
	[string]$WslDir = '',
	# Rerun the CMake configure step even if a cache already exists
	[switch]$Reconfigure,
	# Do not copy the built binary back into the Windows source directory
	[switch]$NoCopy
)

$ErrorActionPreference = 'Stop'
[Console]::OutputEncoding = [System.Text.Encoding]::UTF8

if (-not (Get-Command wsl.exe -ErrorAction SilentlyContinue)) {
	throw 'wsl.exe not found. Install WSL first.'
}

$Source = (Resolve-Path -LiteralPath $Source).Path
if (-not (Test-Path -LiteralPath (Join-Path $Source 'CMakePresets.json'))) {
	throw "No CMakePresets.json in '$Source'. Run this from the Canary repository root or pass -Source."
}

$wslBase = @()
if ($Distro) { $wslBase += @('-d', $Distro) }

# Translate the Windows path to its /mnt/... equivalent
$srcWsl = (& wsl.exe @wslBase --exec wslpath -a ($Source -replace '\\', '/'))
if ($LASTEXITCODE -ne 0 -or -not $srcWsl) {
	throw 'Could not reach WSL. Is a distribution installed (wsl -l -v)?'
}
$srcWsl = $srcWsl.Trim()

function ConvertTo-BashLiteral([string]$s) {
	return "'" + ($s -replace "'", "'\''") + "'"
}

$bash = @"
set -euo pipefail
SRC=$(ConvertTo-BashLiteral $srcWsl)
DEST=$(ConvertTo-BashLiteral $WslDir)
PRESET=$(ConvertTo-BashLiteral $Preset)
TARGET=$(ConvertTo-BashLiteral $Target)
RECONFIGURE=$(if ($Reconfigure) { '1' } else { '0' })
COPY_BACK=$(if ($NoCopy) { '0' } else { '1' })

[ -n "`$DEST" ] || DEST="`$HOME/`$(basename "`$SRC")"
DEST="`${DEST/#\~/`$HOME}"
export VCPKG_ROOT="`${VCPKG_ROOT:-`$HOME/vcpkg}"

if [ ! -x "`$VCPKG_ROOT/vcpkg" ]; then
	echo "error: vcpkg not found at `$VCPKG_ROOT. Run the WSL setup script first." >&2
	exit 1
fi
for tool in rsync cmake ninja g++ git; do
	command -v "`$tool" >/dev/null || { echo "error: '`$tool' is not installed in WSL." >&2; exit 1; }
done

echo "==> Syncing `$SRC -> `$DEST"
mkdir -p "`$DEST"
rsync -a --delete \
	--exclude 'build/' --exclude 'vcpkg_installed/' --exclude '.vs/' --exclude 'out/' \
	--exclude "/`$TARGET" \
	"`$SRC/" "`$DEST/"

cd "`$DEST"

# The builtin vcpkg registry resolves versions from the local vcpkg checkout, so it must
# contain the project's baseline commit. Only ever move vcpkg forward: newer checkouts
# still know every older version, so other projects sharing ~/vcpkg keep working.
BASELINE=""
if [ -f vcpkg-configuration.json ]; then
	BASELINE=`$(grep -o '"baseline"[[:space:]]*:[[:space:]]*"[0-9a-f]\{40\}"' vcpkg-configuration.json | head -n1 | grep -o '[0-9a-f]\{40\}' || true)
fi
if [ -z "`$BASELINE" ]; then
	BASELINE=`$(grep -o '"builtin-baseline"[[:space:]]*:[[:space:]]*"[0-9a-f]\{40\}"' vcpkg.json | grep -o '[0-9a-f]\{40\}' || true)
fi
if [ -n "`$BASELINE" ] && ! git -C "`$VCPKG_ROOT" merge-base --is-ancestor "`$BASELINE" HEAD 2>/dev/null; then
	echo "==> Updating vcpkg to baseline `$BASELINE"
	git -C "`$VCPKG_ROOT" cat-file -e "`$BASELINE^{commit}" 2>/dev/null || git -C "`$VCPKG_ROOT" fetch origin
	git -C "`$VCPKG_ROOT" -c advice.detachedHead=false checkout "`$BASELINE"
	"`$VCPKG_ROOT/bootstrap-vcpkg.sh" -disableMetrics
	RECONFIGURE=1
fi

# build.ninja only exists after a successful configure; a failed one leaves CMakeCache.txt behind
if [ "`$RECONFIGURE" = 1 ] || [ ! -f "build/`$PRESET/build.ninja" ]; then
	echo "==> Configuring preset `$PRESET"
	cmake --preset "`$PRESET"
fi

echo "==> Building target `$TARGET (preset `$PRESET)"
start=`$(date +%s)
cmake --build --preset "`$PRESET" --target "`$TARGET"
echo "==> Build succeeded in `$((`$(date +%s) - start))s. Binary: `$DEST/`$TARGET (build files in `$DEST/build/`$PRESET)"

if [ "`$COPY_BACK" = 1 ]; then
	if [ -f "`$DEST/`$TARGET" ]; then
		cp -f "`$DEST/`$TARGET" "`$SRC/`$TARGET"
		echo "==> Copied binary to `$SRC/`$TARGET"
	else
		echo "warning: `$DEST/`$TARGET not found; nothing copied back." >&2
	fi
fi
"@

# Ship the script base64-encoded so no quoting survives Windows -> WSL argument passing
$b64 = [Convert]::ToBase64String([System.Text.Encoding]::UTF8.GetBytes(($bash -replace "`r", '')))
$runner = "f=`$(mktemp); printf %s $b64 | base64 -d > `$f; bash `$f; rc=`$?; rm -f `$f; exit `$rc"

Write-Host "==> WSL build: $Source ($Preset / $Target)" -ForegroundColor Cyan
& wsl.exe @wslBase --exec bash -c $runner
$code = $LASTEXITCODE

if ($code -eq 0) {
	# Every successful build bumps the last number in version.txt (15.25.001 -> 15.25.002)
	$versionFile = Join-Path $Source 'version.txt'
	$oldVersion = if (Test-Path -LiteralPath $versionFile) { [System.IO.File]::ReadAllText($versionFile).Trim() } else { '' }
	if ($oldVersion -match '^(\d+\.\d+\.)(\d+)$') {
		$newVersion = $Matches[1] + ([int]$Matches[2] + 1).ToString("D$($Matches[2].Length)")
		[System.IO.File]::WriteAllText($versionFile, $newVersion)
		Write-Host "==> Version: $oldVersion -> $newVersion" -ForegroundColor Green
	} else {
		Write-Warning "version.txt is missing or not in the form 15.25.001 (found '$oldVersion'); version not increased."
	}
	Write-Host '==> Done.' -ForegroundColor Green
} else {
	Write-Host "==> Build failed (exit code $code)." -ForegroundColor Red
}
exit $code
