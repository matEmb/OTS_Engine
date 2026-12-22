<#
.SYNOPSIS
	Deploys the Linux canary binary and changed data files to the VPS over SFTP, with backups.

.DESCRIPTION
	1. Scans the server: MD5 of the remote binary and of every file in the synced data folders.
	   Also hashes the files in -BinaryFiles (default version.txt), which go with the binary.
	2. Compares with the local files and lists what is new or changed; asks for confirmation.
	3. Uploads only those files (psftp / SFTP) into a staging folder next to the server root.
	4. On the server: verifies every staged file's MD5, then
	   - if the binary changes and the systemd service is running, stops it first (the game saves),
	   - backs up the old binary as <binary>.<its modification date and time>,
	   - backs up every overwritten data file to <root>/deploy-backups/<deploy time>/<path>,
	   - moves the new files into place (existing file permissions are kept),
	   - starts the service again, or restarts it when only data files changed (-NoRestart skips that).
	   If anything fails after the service was stopped, it is started again.
	Nothing live is touched until all uploads are complete and verified. Files deleted locally are
	never deleted on the server. Synced folders that do not exist on the server are skipped.
	The password is asked once and passed to PuTTY through a temporary file deleted afterwards.

.EXAMPLE
	.\deploy-canary.ps1
	.\deploy-canary.ps1 -SkipBinary          # only data files
	.\deploy-canary.ps1 -SkipFiles -Force    # only the binary, no confirmation
#>
[CmdletBinding()]
param(
	# Local repository root (holds the built binary and the data folders)
	[string]$Source = (Get-Location).Path,
	[string]$BinaryName = 'canary',
	[string]$HostName = 'vps-778e1b7d.vps.ovh.net',
	[string]$User = 'ubuntu',
	# Remote binary path. If it is a directory, it is treated as the server root holding the binary.
	[string]$RemotePath = '/ots_main/canary',
	# Folders (relative to the repository root and the server root) to sync
	[string[]]$SyncPaths = @('data', 'data-canary', 'data-otservbr-global'),
	# Single files (relative to both roots) that describe the binary: synced with it, skipped by -SkipBinary
	[string[]]$BinaryFiles = @('version.txt'),
	[switch]$SkipBinary,
	[switch]$SkipFiles,
	# Do not restart the systemd service after a data-only deploy (a binary deploy always restarts it)
	[switch]$NoRestart,
	[string]$ServiceName = 'canary',
	# Optional PuTTY host key fingerprint, e.g. 'SHA256:...', to skip the first-connection prompt
	[string]$HostKey = '',
	# Skip the confirmation prompt
	[switch]$Force
)

$ErrorActionPreference = 'Stop'
[Console]::OutputEncoding = [System.Text.Encoding]::UTF8

function Find-PuttyTool([string]$name) {
	$cmd = Get-Command $name -ErrorAction SilentlyContinue
	if ($cmd) { return $cmd.Source }
	$fallback = Join-Path $env:ProgramFiles "PuTTY\$name"
	if (Test-Path -LiteralPath $fallback) { return $fallback }
	throw "$name not found. Install PuTTY (https://www.putty.org) or add it to PATH."
}

function ConvertTo-ShLiteral([string]$s) {
	return "'" + ($s -replace "'", "'\''") + "'"
}

function Get-Md5([string]$path) {
	return (Get-FileHash -LiteralPath $path -Algorithm MD5).Hash.ToLowerInvariant()
}

if ($SkipBinary -and $SkipFiles) { throw 'Nothing to deploy: both -SkipBinary and -SkipFiles were given.' }

$psftp = Find-PuttyTool 'psftp.exe'
$plink = Find-PuttyTool 'plink.exe'

$Source = (Resolve-Path -LiteralPath $Source).Path.TrimEnd('\')
$localBinary = Join-Path $Source $BinaryName
if (-not $SkipBinary -and -not (Test-Path -LiteralPath $localBinary -PathType Leaf)) {
	throw "Local binary '$localBinary' not found. Build it with .\build-linux-wsl.ps1 or use -SkipBinary."
}

$stamp = Get-Date -Format 'yyyyMMdd-HHmmss'
$utf8NoBom = New-Object System.Text.UTF8Encoding $false
$tmpDir = Join-Path ([IO.Path]::GetTempPath()) ("canary-deploy-" + [guid]::NewGuid().ToString('N'))
New-Item -ItemType Directory -Path $tmpDir | Out-Null
$pwFile = Join-Path $tmpDir 'pw'

function Write-UnixFile([string]$path, [string]$text) {
	[IO.File]::WriteAllText($path, ($text -replace "`r", ''), $utf8NoBom)
}

$exitCode = 1
try {
	$securePw = Read-Host "Password for $User@$HostName" -AsSecureString
	$bstr = [Runtime.InteropServices.Marshal]::SecureStringToBSTR($securePw)
	try { [IO.File]::WriteAllText($pwFile, [Runtime.InteropServices.Marshal]::PtrToStringBSTR($bstr), $utf8NoBom) }
	finally { [Runtime.InteropServices.Marshal]::ZeroFreeBSTR($bstr) }

	$common = @('-l', $User, '-pwfile', $pwFile)
	if ($HostKey) { $common += @('-hostkey', $HostKey) }

	# --- 1. Scan the server ---
	$dirList = ($SyncPaths | ForEach-Object { ConvertTo-ShLiteral $_.Trim('/\').Replace('\', '/') }) -join ' '
	if ($SkipFiles) { $dirList = '' }
	$binFileRels = @()
	if (-not $SkipBinary) {
		foreach ($f in $BinaryFiles) {
			$rel = $f.Trim('/\').Replace('\', '/')
			if (-not $rel -or $rel -match '(^|/)\.\.(/|$)') { throw "Invalid -BinaryFiles entry '$f'." }
			$binFileRels += $rel
		}
	}
	$binFileList = ($binFileRels | ForEach-Object { ConvertTo-ShLiteral $_ }) -join ' '
	$scan = @"
set -eu
P=$(ConvertTo-ShLiteral $RemotePath)
P="`${P%/}"
if [ -d "`$P" ]; then ROOT="`$P"; BIN="`$P/$BinaryName"; else ROOT=`$(dirname "`$P"); BIN="`$P"; fi
echo "ROOT `$ROOT"
echo "BIN `$BIN"
if [ -f "`$BIN" ]; then echo "BINMD5 `$(md5sum < "`$BIN" | cut -d' ' -f1)"; fi
cd "`$ROOT"
for d in $dirList; do
	if [ -d "`$d" ]; then
		echo "DIR `$d"
		find "`$d" -type f -print0 | xargs -0 -r md5sum | sed 's/^/F /'
	fi
done
for f in $binFileList; do
	if [ -f "`$f" ]; then md5sum -- "`$f" | sed 's/^/F /'; fi
done
"@
	$scanFile = Join-Path $tmpDir 'scan.sh'
	Write-UnixFile $scanFile $scan

	Write-Host "==> Scanning $User@${HostName}:$RemotePath" -ForegroundColor Cyan
	# Not -batch: lets PuTTY ask to trust the host key on the first connection
	$scanOut = & $plink @common -m $scanFile $HostName
	if ($LASTEXITCODE -ne 0) { throw 'Remote scan failed.' }

	$remoteRoot = $null; $remoteBin = $null; $remoteBinMd5 = $null
	$remoteDirs = @{}
	$remoteHashes = @{}
	foreach ($line in $scanOut) {
		if ($line -match '^ROOT (.+)$') { $remoteRoot = $Matches[1] }
		elseif ($line -match '^BIN (.+)$') { $remoteBin = $Matches[1] }
		elseif ($line -match '^BINMD5 ([0-9a-f]{32})$') { $remoteBinMd5 = $Matches[1] }
		elseif ($line -match '^DIR (.+)$') { $remoteDirs[$Matches[1]] = $true }
		elseif ($line -match '^F ([0-9a-f]{32})  (.+)$') { $remoteHashes[$Matches[2]] = $Matches[1] }
	}
	if (-not $remoteRoot -or -not $remoteBin) { throw "Unexpected scan output:`n$($scanOut -join "`n")" }

	# --- 2. Compare ---
	$deployBinary = $false
	if (-not $SkipBinary) {
		$deployBinary = ($remoteBinMd5 -ne (Get-Md5 $localBinary))
	}

	$changes = New-Object System.Collections.Generic.List[object]
	if (-not $SkipFiles) {
		foreach ($dir in $SyncPaths) {
			$rel = $dir.Trim('/\').Replace('\', '/')
			$localDir = Join-Path $Source $rel
			if (-not (Test-Path -LiteralPath $localDir -PathType Container)) { continue }
			if (-not $remoteDirs.ContainsKey($rel)) {
				Write-Host "    skipping '$rel': not present on the server" -ForegroundColor DarkYellow
				continue
			}
			Get-ChildItem -LiteralPath $localDir -Recurse -File -Force | ForEach-Object {
				$relPath = $_.FullName.Substring($Source.Length + 1).Replace('\', '/')
				$md5 = Get-Md5 $_.FullName
				if (-not $remoteHashes.ContainsKey($relPath)) {
					$changes.Add([pscustomobject]@{ Rel = $relPath; Local = $_.FullName; Md5 = $md5; Kind = 'new' })
				} elseif ($remoteHashes[$relPath] -ne $md5) {
					$changes.Add([pscustomobject]@{ Rel = $relPath; Local = $_.FullName; Md5 = $md5; Kind = 'changed' })
				}
			}
		}
	}
	foreach ($rel in $binFileRels) {
		$local = Join-Path $Source $rel.Replace('/', '\')
		if (-not (Test-Path -LiteralPath $local -PathType Leaf)) {
			Write-Host "    skipping '$rel': not found locally" -ForegroundColor DarkYellow
			continue
		}
		$md5 = Get-Md5 $local
		if (-not $remoteHashes.ContainsKey($rel)) {
			$changes.Add([pscustomobject]@{ Rel = $rel; Local = $local; Md5 = $md5; Kind = 'new' })
		} elseif ($remoteHashes[$rel] -ne $md5) {
			$changes.Add([pscustomobject]@{ Rel = $rel; Local = $local; Md5 = $md5; Kind = 'changed' })
		}
	}

	Write-Host "==> Plan (server root $remoteRoot)" -ForegroundColor Cyan
	if (-not $SkipBinary) {
		if ($deployBinary) {
			$item = Get-Item -LiteralPath $localBinary
			Write-Host ("    binary   {0} ({1:N1} MB, built {2})" -f $remoteBin, ($item.Length / 1MB), $item.LastWriteTime)
		} else {
			Write-Host "    binary   unchanged"
		}
	}
	if (-not $SkipFiles -or $changes.Count -gt 0) {
		$shown = 0
		foreach ($c in $changes) {
			if ($shown -ge 50) { Write-Host "    ... and $($changes.Count - 50) more"; break }
			Write-Host ("    {0,-8} {1}" -f $c.Kind, $c.Rel)
			$shown++
		}
		Write-Host ("    files    {0} new, {1} changed" -f @($changes | Where-Object Kind -eq 'new').Count, @($changes | Where-Object Kind -eq 'changed').Count)
	}

	if (-not $deployBinary -and $changes.Count -eq 0) {
		Write-Host '==> Server is up to date. Nothing to deploy.' -ForegroundColor Green
		exit 0  # the finally block still removes the temp folder
	}
	if (-not $Force) {
		$answer = Read-Host 'Deploy? [y/N]'
		if ($answer -notmatch '^(y|yes)$') { Write-Host 'Aborted.'; exit 1 }
	}

	# --- 3. Upload into a staging folder ---
	$stage = "$($remoteRoot.TrimEnd('/'))/.deploy-staging-$stamp"
	$manifest = New-Object System.Text.StringBuilder
	$fileList = New-Object System.Text.StringBuilder
	$dirs = New-Object 'System.Collections.Generic.SortedSet[string]'
	foreach ($c in $changes) {
		$parts = $c.Rel.Split('/')
		for ($i = 1; $i -lt $parts.Length; $i++) { [void]$dirs.Add(($parts[0..($i - 1)] -join '/')) }
		[void]$manifest.Append("$($c.Md5)  $($c.Rel)`n")
		[void]$fileList.Append("$($c.Rel)`n")
	}
	if ($deployBinary) { [void]$manifest.Append("$(Get-Md5 $localBinary)  .bin/$BinaryName`n") }

	$manifestFile = Join-Path $tmpDir 'manifest'
	$fileListFile = Join-Path $tmpDir 'files'
	Write-UnixFile $manifestFile $manifest.ToString()
	Write-UnixFile $fileListFile $fileList.ToString()

	$batch = New-Object System.Text.StringBuilder
	[void]$batch.Append("mkdir `"$stage`"`n")
	# Parents before children (sort by depth)
	foreach ($d in ($dirs | Sort-Object { ($_ -split '/').Count }, { $_ })) { [void]$batch.Append("mkdir `"$stage/$d`"`n") }
	foreach ($c in $changes) { [void]$batch.Append("put `"$($c.Local)`" `"$stage/$($c.Rel)`"`n") }
	if ($deployBinary) {
		[void]$batch.Append("mkdir `"$stage/.bin`"`n")
		[void]$batch.Append("put `"$localBinary`" `"$stage/.bin/$BinaryName`"`n")
	}
	[void]$batch.Append("put `"$manifestFile`" `"$stage/.manifest`"`n")
	[void]$batch.Append("put `"$fileListFile`" `"$stage/.files`"`n")
	$batchFile = Join-Path $tmpDir 'upload.txt'
	Write-UnixFile $batchFile $batch.ToString()

	Write-Host "==> Uploading $($changes.Count + [int]$deployBinary) file(s) to $stage" -ForegroundColor Cyan
	& $psftp @common -batch -b $batchFile $HostName
	if ($LASTEXITCODE -ne 0) {
		Write-Host '==> Upload failed; removing the staging folder.' -ForegroundColor Red
		$cleanupFile = Join-Path $tmpDir 'cleanup.sh'
		Write-UnixFile $cleanupFile "rm -rf $(ConvertTo-ShLiteral $stage)`n"
		& $plink @common -batch -m $cleanupFile $HostName
		throw 'Upload failed. The server was not changed.'
	}

	# --- 4. Verify, back up, swap in ---
	$finalize = @"
set -eu
ROOT=$(ConvertTo-ShLiteral $remoteRoot)
STAGE=$(ConvertTo-ShLiteral $stage)
BIN=$(ConvertTo-ShLiteral $remoteBin)
DEPLOY_BIN=$([int]$deployBinary)
RESTART=$([int](-not $NoRestart))
SERVICE=$(ConvertTo-ShLiteral $ServiceName)
BACKUP_DIR="`$ROOT/deploy-backups/$stamp"
SERVICE_STOPPED=0
SERVICE_STARTED=0

start_service() {
	echo "==> Starting service `$SERVICE"
	sudo -n systemctl start "`$SERVICE"
	SERVICE_STARTED=1
}
# If anything fails after the service was stopped, bring the server back up
on_exit() {
	rc=`$?
	if [ "`$SERVICE_STOPPED" = 1 ] && [ "`$SERVICE_STARTED" = 0 ]; then
		echo "==> Deploy failed after stopping the service; starting it again" >&2
		sudo -n systemctl start "`$SERVICE" || true
	fi
	exit `$rc
}
trap on_exit EXIT

HAS_SERVICE=0
if systemctl cat "`$SERVICE" >/dev/null 2>&1; then HAS_SERVICE=1; fi

cd "`$STAGE"
if ! md5sum -c --quiet .manifest; then
	echo "error: uploaded files failed verification; the server was not changed." >&2
	cd /; rm -rf "`$STAGE"
	exit 1
fi

if [ "`$DEPLOY_BIN" = 1 ]; then
	chmod 755 ".bin/$BinaryName"
	if [ "`$HAS_SERVICE" = 1 ]; then
		if [ "`$(systemctl is-active "`$SERVICE" || true)" != inactive ]; then
			echo "==> Stopping service `$SERVICE (the game saves while stopping; this can take a while)"
			if ! sudo -n systemctl stop "`$SERVICE"; then
				echo "error: could not stop `$SERVICE (sudo rule missing? rerun install-canary-service.sh). The server was not changed." >&2
				cd /; rm -rf "`$STAGE"
				exit 1
			fi
			SERVICE_STOPPED=1
			echo "==> Service stopped"
		fi
	elif pgrep -f "^`$BIN( |`$)" >/dev/null; then
		echo "warning: `$BIN is running outside a service (screen?); it keeps running the old binary until you restart it." >&2
	fi
	if [ -e "`$BIN" ]; then
		BACKUP="`$BIN.`$(date -r "`$BIN" +%Y-%m-%d_%H-%M-%S)"
		if [ -e "`$BACKUP" ]; then
			n=1
			while [ -e "`$BACKUP.`$n" ]; do n=`$((n + 1)); done
			BACKUP="`$BACKUP.`$n"
		fi
		# Hard link keeps the old binary (and its timestamp) without copying; fall back to a copy
		ln "`$BIN" "`$BACKUP" 2>/dev/null || cp -p "`$BIN" "`$BACKUP"
		echo "==> Binary backup: `$BACKUP"
	fi
	mv -f ".bin/$BinaryName" "`$BIN"
	echo "==> Binary deployed: `$BIN"
fi

updated=0
while IFS= read -r rel; do
	[ -n "`$rel" ] || continue
	dst="`$ROOT/`$rel"
	if [ -e "`$dst" ]; then
		mkdir -p "`$BACKUP_DIR/`$(dirname "`$rel")"
		cp -p "`$dst" "`$BACKUP_DIR/`$rel"
		chmod --reference="`$dst" "`$rel"
		echo "    updated `$rel"
	else
		mkdir -p "`$(dirname "`$dst")"
		echo "    added   `$rel"
	fi
	mv -f "`$rel" "`$dst"
	updated=`$((updated + 1))
done < .files

cd /
rm -rf "`$STAGE"
echo "==> `$updated data file(s) deployed."
if [ -d "`$BACKUP_DIR" ]; then echo "==> Replaced files backed up in `$BACKUP_DIR"; fi

if [ "`$SERVICE_STOPPED" = 1 ]; then
	start_service
elif [ "`$RESTART" = 1 ]; then
	if [ "`$HAS_SERVICE" = 0 ]; then
		echo "warning: service `$SERVICE is not installed (run install-canary-service.sh); restart the server yourself." >&2
	else
		echo "==> Restarting service `$SERVICE (the game saves while stopping)"
		sudo -n systemctl restart "`$SERVICE"
		SERVICE_STARTED=1
	fi
fi

if [ "`$SERVICE_STARTED" = 1 ]; then
	sleep 3
	systemctl status "`$SERVICE" --no-pager -n 15 || true
	if ! systemctl is-active --quiet "`$SERVICE"; then
		echo "error: `$SERVICE is not running after the start; check: journalctl -u `$SERVICE -n 100" >&2
		exit 1
	fi
fi
"@
	$finalizeFile = Join-Path $tmpDir 'finalize.sh'
	Write-UnixFile $finalizeFile $finalize

	Write-Host '==> Verifying and swapping in' -ForegroundColor Cyan
	& $plink @common -batch -m $finalizeFile $HostName
	if ($LASTEXITCODE -ne 0) { throw 'Remote deploy step failed (see the output above).' }

	if ($deployBinary -or -not $NoRestart) {
		Write-Host "==> Done. Follow the output with: journalctl -u $ServiceName -f" -ForegroundColor Green
	} else {
		Write-Host '==> Done. The service was not restarted (-NoRestart); reload or restart for script changes to take effect.' -ForegroundColor Green
	}
	$exitCode = 0
}
catch {
	Write-Host "==> $($_.Exception.Message)" -ForegroundColor Red
}
finally {
	Remove-Item -LiteralPath $tmpDir -Recurse -Force -ErrorAction SilentlyContinue
}
exit $exitCode
