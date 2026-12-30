# Installs the compiler on Windows from the archive of a release.
#
#   irm https://raw.githubusercontent.com/algolandlabs/mete/main/scripts/install.ps1 | iex
#
# METE_VERSION names another version, METE_URL another address the files are at.
# It goes to ~\.mete\versions\VERSION (METE_HOME names another folder than ~\.mete),
# whose `bin` is put in the user's PATH in place of an earlier version's. To take it
# away: remove the folder, and the entry from the PATH.

# In a block of its own: with `iex` it runs in the user's session, whose settings stay.
& {
	$ErrorActionPreference = 'Stop'
	# The bar makes a download many times slower in Windows PowerShell 5.
	$ProgressPreference = 'SilentlyContinue'
	[Net.ServicePointManager]::SecurityProtocol = [Net.ServicePointManager]::SecurityProtocol -bor [Net.SecurityProtocolType]::Tls12

	$release = '1.0.0-beta.4'
	$version = if ($env:METE_VERSION) { $env:METE_VERSION } else { $release }
	$url = if ($env:METE_URL) { $env:METE_URL } else { "https://github.com/algolandlabs/mete/releases/download/v$version" }
	$root = if ($env:METE_HOME) { $env:METE_HOME } else { Join-Path $HOME '.mete' }
	if (-not [Environment]::Is64BitOperatingSystem) { throw 'mete needs a 64-bit Windows' }

	$name = "mete-$version-x86_64-windows"
	# On the disk it goes to: a folder cannot be moved to another one.
	$work = Join-Path $root ('new-' + [Guid]::NewGuid().ToString())
	New-Item -ItemType Directory -Force $work | Out-Null
	try {
		$zip = Join-Path $work "$name.zip"
		$sums = Join-Path $work 'SHA256SUMS'
		Invoke-WebRequest -UseBasicParsing "$url/SHA256SUMS" -OutFile $sums
		Invoke-WebRequest -UseBasicParsing "$url/$name.zip" -OutFile $zip
		$line = Get-Content $sums | Where-Object { $_.EndsWith("  $name.zip") }
		if (-not $line) { throw "SHA256SUMS does not name $name.zip" }
		$expected = ($line -split ' ')[0]
		if ((Get-FileHash -Algorithm SHA256 $zip).Hash -ne $expected) {
			throw "$name.zip is damaged: its SHA-256 is not the one of SHA256SUMS"
		}
		Expand-Archive $zip -DestinationPath $work
		$versions = Join-Path $root 'versions'
		$to = Join-Path $versions $version
		New-Item -ItemType Directory -Force $versions | Out-Null
		if (Test-Path $to) { Remove-Item -Recurse -Force $to }
		Move-Item (Join-Path $work $name) $to
	} finally {
		Remove-Item -Recurse -Force $work
	}

	$bin = Join-Path $to 'bin'
	& (Join-Path $bin 'mete.exe') --version
	$old = [Environment]::GetEnvironmentVariable('Path', 'User')
	$kept = @("$old" -split ';' | Where-Object { $_ -and -not $_.StartsWith("$versions\") })
	[Environment]::SetEnvironmentVariable('Path', ((@($bin) + $kept) -join ';'), 'User')
	$env:Path = "$bin;$env:Path"
	Write-Host "$bin is in your PATH: open a new terminal, then ``mete new hello``"
}
