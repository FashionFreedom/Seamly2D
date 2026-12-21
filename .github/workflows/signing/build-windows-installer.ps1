param(
    [Parameter(Mandatory)]
    [string]$Stage,
    [Parameter(Mandatory)]
    [string]$InstallerScript,
    [Parameter(Mandatory)]
    [string]$Java,
    [Parameter(Mandatory)]
    [string]$JsignJar,
    [Parameter(Mandatory)]
    [string]$MakeNsis,
    [Parameter(Mandatory)]
    [string]$SevenZip,
    [string]$SelfSignedVerifier
)

$ErrorActionPreference = 'Stop'
$stageDirectory = (Resolve-Path -LiteralPath $Stage).Path
$installerScriptPath = (Resolve-Path -LiteralPath $InstallerScript).Path
$makeNsisPath = (Resolve-Path -LiteralPath $MakeNsis).Path
$installer = Join-Path $stageDirectory 'Seamly2D-installer.exe'
$signer = Join-Path $PSScriptRoot 'sign-windows.ps1'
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
    $signingParameters = @{
        Java = (Resolve-Path -LiteralPath $Java).Path
        JsignJar = (Resolve-Path -LiteralPath $JsignJar).Path
    }
    if ($env:SIGN_WINDOWS_WITH_AZURE -ne 'true') {
        $signingParameters.SelfSignedVerifier = (Resolve-Path -LiteralPath $SelfSignedVerifier).Path
        $rsa = [Security.Cryptography.RSA]::Create(3072)
        $request = [Security.Cryptography.X509Certificates.CertificateRequest]::new(
            'CN=Seamly Windows Temporary Signing', $rsa, 'SHA256',
            [Security.Cryptography.RSASignaturePadding]::Pkcs1)
        $usages = [Security.Cryptography.OidCollection]::new()
        [void]$usages.Add([Security.Cryptography.Oid]::new('1.3.6.1.5.5.7.3.3'))
        $request.CertificateExtensions.Add(
            [Security.Cryptography.X509Certificates.X509EnhancedKeyUsageExtension]::new($usages, $false))
        $request.CertificateExtensions.Add(
            [Security.Cryptography.X509Certificates.X509KeyUsageExtension]::new('DigitalSignature', $true))
        $now = [DateTimeOffset]::UtcNow
        $certificate = $request.CreateSelfSigned($now.AddDays(-1), $now.AddYears(1))
        try {
            $env:SEAMLY_TEMP_SIGNING_PASSWORD = [Convert]::ToHexString([Security.Cryptography.RandomNumberGenerator]::GetBytes(24))
            $signingParameters.SelfSignedPfx = Join-Path $scratchPath 'temporary-signing.pfx'
            $signingParameters.CertificateChain = Join-Path $scratchPath 'temporary-signing.pem'
            [IO.File]::WriteAllBytes($signingParameters.SelfSignedPfx,
                $certificate.Export('Pkcs12', $env:SEAMLY_TEMP_SIGNING_PASSWORD))
            Set-Content -LiteralPath $signingParameters.CertificateChain -Value $certificate.ExportCertificatePem() -Encoding ascii
        } finally {
            $certificate.Dispose()
            $rsa.Dispose()
        }
    }

    $payload = @(Get-ChildItem -LiteralPath $stageDirectory -Recurse -File |
        Where-Object { $_.Extension -in '.exe', '.dll' })
    $payloadNames = $payload.Name
    if ($payloadNames -notcontains 'seamly2d.exe' -or $payloadNames -notcontains 'seamlyme.exe' -or
        -not ($payloadNames -like 'xerces-c_*.dll')) {
        throw 'The payload must include Seamly2D, SeamlyMe, and the Xerces DLL.'
    }

    & $signer -Path $stageDirectory @signingParameters
    $hashes = @{}
    foreach ($file in $payload) {
        $relativePath = [IO.Path]::GetRelativePath($stageDirectory, $file.FullName)
        $hashes[$relativePath] = (Get-FileHash -LiteralPath $file.FullName -Algorithm SHA256).Hash
    }

    # Use a signed copy of the NSIS plug-in.
    $pluginDirectory = (New-Item -ItemType Directory -Path (Join-Path $scratchPath 'plugins')).FullName
    $systemPlugin = Join-Path $pluginDirectory 'System.dll'
    $stockSystemPlugin = Join-Path (Split-Path -Parent $makeNsisPath) 'Plugins\x86-unicode\System.dll'
    Copy-Item -LiteralPath $stockSystemPlugin -Destination $systemPlugin
    & $signer -Path $systemPlugin @signingParameters
    $hashes['$PLUGINSDIR\System.dll'] = (Get-FileHash -LiteralPath $systemPlugin -Algorithm SHA256).Hash

    # Keep a verified copy of the uninstaller for the hash check.
    $signedUninstaller = Join-Path $scratchPath 'uninstall.exe'
    $powerShell = Join-Path $PSHOME 'pwsh.exe'
    $command = 'call "{0}" -NoProfile -NonInteractive -File "{1}" -SignedCopy "{2}"' -f $powerShell, $signer, $signedUninstaller
    foreach ($parameter in $signingParameters.GetEnumerator()) {
        $command += ' -{0} "{1}"' -f $parameter.Key, $parameter.Value
    }
    $env:SEAMLY_NSIS_UNINSTALLER_COMMAND = $command
    Push-Location $scratchPath
    try {
        & $makeNsisPath '/NOCONFIG' '/NOCD' '/DSEAMLY_SIGN_UNINSTALLER' `
            "/DSEAMLY_INSTALLER_STAGE=$stageDirectory" "/DSEAMLY_NSIS_PLUGIN_DIR=$pluginDirectory" $installerScriptPath
        if ($LASTEXITCODE -ne 0) { throw "NSIS failed with exit code $LASTEXITCODE." }
    } finally {
        Pop-Location
        Remove-Item -LiteralPath Env:SEAMLY_NSIS_UNINSTALLER_COMMAND
    }
    $hashes['uninstall.exe'] = (Get-FileHash -LiteralPath $signedUninstaller -Algorithm SHA256).Hash
    & $signer -Path $installer @signingParameters

    $extracted = Join-Path $scratchPath 'extracted'
    $extraction = & $SevenZip x -y -tNsis "-o$extracted" $installer
    if ($LASTEXITCODE -ne 0) { throw "7-Zip failed to extract the signed installer: $extraction" }
    foreach ($relativePath in $hashes.Keys) {
        $file = Join-Path $extracted $relativePath
        if (-not (Test-Path -LiteralPath $file -PathType Leaf)) {
            $file = Join-Path (Join-Path $extracted '$INSTDIR') $relativePath
        }
        if ((Get-FileHash -LiteralPath $file -Algorithm SHA256).Hash -ne $hashes[$relativePath]) {
            throw "Installer payload differs from the signed file: $relativePath"
        }
    }
    Write-Output "Verified $($hashes.Count) signed payload files, including both apps, Xerces, System.dll, and the uninstaller."
} finally {
    Remove-Item -LiteralPath Env:SEAMLY_TEMP_SIGNING_PASSWORD -ErrorAction SilentlyContinue
    Remove-Item -LiteralPath $scratchPath -Recurse -Force
}
