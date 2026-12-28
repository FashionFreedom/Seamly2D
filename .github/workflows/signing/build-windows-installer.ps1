param(
    [Parameter(Mandatory)]
    [string]$Stage,
    [Parameter(Mandatory)]
    [string]$InstallerScript,
    [string]$Java,
    [string]$JsignJar,
    [Parameter(Mandatory)]
    [string]$MakeNsis,
    [Parameter(Mandatory)]
    [string]$SevenZip
)

$ErrorActionPreference = 'Stop'
$stageDirectory = (Resolve-Path -LiteralPath $Stage).Path
$installerScriptPath = (Resolve-Path -LiteralPath $InstallerScript).Path
$makeNsisPath = (Resolve-Path -LiteralPath $MakeNsis).Path
$installer = Join-Path $stageDirectory 'Seamly2D-installer.exe'
$signer = Join-Path $PSScriptRoot 'sign-windows.ps1'
$useAzure = $env:SIGN_WINDOWS_WITH_AZURE -eq 'true'
foreach ($name in 'Seamly2D-installer.exe', 'uninstall.exe', '$PLUGINSDIR') {
    if (Test-Path -LiteralPath (Join-Path $stageDirectory $name)) {
        throw "The Windows payload contains a reserved installer path: $name"
    }
}
$scratch = [IO.Directory]::CreateTempSubdirectory('seamly-installer-')
$scratchPath = (Resolve-Path -LiteralPath $scratch.FullName).Path
if ((Split-Path -Parent $scratchPath) -ne [IO.Path]::GetTempPath().TrimEnd('\', '/')) {
    throw 'The installer verification directory must be inside the temporary directory.'
}

try {
    $payload = @(Get-ChildItem -LiteralPath $stageDirectory -Recurse -File |
        Where-Object { $_.Extension -in '.exe', '.dll' })
    $payloadNames = $payload.Name
    if ($payloadNames -notcontains 'seamly2d.exe' -or $payloadNames -notcontains 'seamlyme.exe' -or
        -not ($payloadNames -like 'xerces-c_*.dll')) {
        throw 'The payload must include Seamly2D, SeamlyMe, and the Xerces DLL.'
    }

    if ($useAzure) {
        $signingParameters = @{
            Java = (Resolve-Path -LiteralPath $Java).Path
            JsignJar = (Resolve-Path -LiteralPath $JsignJar).Path
        }
        & $signer -Path $stageDirectory @signingParameters
    }
    
    $hashes = @{}
    foreach ($file in $payload) {
        $relativePath = [IO.Path]::GetRelativePath($stageDirectory, $file.FullName)
        # this script hashes every .exe in the stage folder. Then it looks for each file 
        # under the extracted root or $INSTDIR. Without the following statement for vc_redist 
        # the script would not find the vc_redist files so the CI would fail.
        if ($relativePath -like 'vc_redist.*.exe') {
            # The installer extracts the VC++ runtime installers to $PLUGINSDIR.
            $relativePath = Join-Path '$PLUGINSDIR' $relativePath
        }
        $hashes[$relativePath] = (Get-FileHash -LiteralPath $file.FullName -Algorithm SHA256).Hash
    }

    $pluginDirectory = Join-Path (Split-Path -Parent $makeNsisPath) 'Plugins\x86-unicode'
    $systemPlugin = Join-Path $pluginDirectory 'System.dll'
    if ($useAzure) {
        # Keep the signing copy outside the NSIS tool directory.
        $pluginDirectory = (New-Item -ItemType Directory -Path (Join-Path $scratchPath 'plugins')).FullName
        Copy-Item -LiteralPath $systemPlugin -Destination $pluginDirectory
        $systemPlugin = Join-Path $pluginDirectory 'System.dll'
        & $signer -Path $systemPlugin @signingParameters
    }
    $hashes['$PLUGINSDIR\System.dll'] = (Get-FileHash -LiteralPath $systemPlugin -Algorithm SHA256).Hash

    # Save the generated uninstaller for the hash check.
    $generatedUninstaller = Join-Path $scratchPath 'uninstall.exe'
    $command = 'copy /B /Y "%1" "{0}"' -f $generatedUninstaller
    if ($useAzure) {
        $powerShell = Join-Path $PSHOME 'pwsh.exe'
        $command = 'call "{0}" -NoProfile -NonInteractive -File "{1}" -Path "%1" -SignedCopy "{2}"' -f $powerShell, $signer, $generatedUninstaller
        foreach ($parameter in $signingParameters.GetEnumerator()) {
            $command += ' -{0} "{1}"' -f $parameter.Key, $parameter.Value
        }
    }
    $env:SEAMLY_NSIS_UNINSTALLER_COMMAND = $command
    Push-Location $scratchPath
    try {
        & $makeNsisPath '/NOCONFIG' '/NOCD' '/DSEAMLY_CAPTURE_UNINSTALLER' `
            "/DSEAMLY_INSTALLER_STAGE=$stageDirectory" "/DSEAMLY_NSIS_PLUGIN_DIR=$pluginDirectory" $installerScriptPath
        if ($LASTEXITCODE -ne 0) { throw "NSIS failed with exit code $LASTEXITCODE." }
    } finally {
        Pop-Location
        Remove-Item -LiteralPath Env:SEAMLY_NSIS_UNINSTALLER_COMMAND
    }
    $hashes['uninstall.exe'] = (Get-FileHash -LiteralPath $generatedUninstaller -Algorithm SHA256).Hash
    if ($useAzure) {
        & $signer -Path $installer @signingParameters
    }

    $extracted = Join-Path $scratchPath 'extracted'
    $extraction = & $SevenZip x -y -tNsis "-o$extracted" $installer
    if ($LASTEXITCODE -ne 0) { throw "7-Zip failed to extract the signed installer: $extraction" }
    foreach ($relativePath in $hashes.Keys) {
        $file = Join-Path $extracted $relativePath
        if (-not (Test-Path -LiteralPath $file -PathType Leaf)) {
            $file = Join-Path (Join-Path $extracted '$INSTDIR') $relativePath
        }
        if ((Get-FileHash -LiteralPath $file -Algorithm SHA256).Hash -ne $hashes[$relativePath]) {
            throw "Installer payload differs from the input file: $relativePath"
        }
    }
    Write-Output "Verified $($hashes.Count) payload files, including both apps, Xerces, System.dll, and the uninstaller."
} finally {
    Remove-Item -LiteralPath $scratchPath -Recurse -Force
}
