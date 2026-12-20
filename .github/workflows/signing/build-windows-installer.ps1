param(
    [Parameter(Mandatory)]
    [string]$Stage,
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
$installer = Join-Path $stageDirectory 'Seamly2D-installer.exe'
$scratch = [IO.Directory]::CreateTempSubdirectory('seamly-installer-')
$scratchPath = (Resolve-Path -LiteralPath $scratch.FullName).Path
if ((Split-Path -Parent $scratchPath) -ne [IO.Path]::GetTempPath().TrimEnd('\', '/')) {
    throw 'The installer verification directory must be inside the temporary directory.'
}

try {
    $signingParameters = @{ JsignJar = (Resolve-Path -LiteralPath $JsignJar).Path }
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
        Where-Object { $_.Extension -in '.exe', '.dll' -and $_.FullName -ne $installer })
    if (Test-Path -LiteralPath (Join-Path $stageDirectory 'uninstall.exe')) {
        throw 'Remove the staged uninstall.exe so NSIS can generate the uninstaller.'
    }
    $payloadNames = $payload.Name
    if ($payloadNames -notcontains 'seamly2d.exe' -or $payloadNames -notcontains 'seamlyme.exe' -or
        -not ($payloadNames -like 'xerces-c_*.dll')) {
        throw 'The payload must include Seamly2D, SeamlyMe, and the Xerces DLL.'
    }

    & "$PSScriptRoot/sign-windows.ps1" -Path $stageDirectory @signingParameters
    $hashes = @{}
    foreach ($file in $payload) {
        $relativePath = [IO.Path]::GetRelativePath($stageDirectory, $file.FullName)
        $hashes[$relativePath] = (Get-FileHash -LiteralPath $file.FullName -Algorithm SHA256).Hash
    }

    # Keep a verified copy of the uninstaller for the hash check.
    $signedUninstaller = Join-Path $scratchPath 'uninstall.exe'
    $signer = Join-Path $PSScriptRoot 'sign-windows.ps1'
    $command = 'pwsh.exe -NoProfile -NonInteractive -File "{0}" -SignedCopy "{1}"' -f $signer, $signedUninstaller
    foreach ($parameter in $signingParameters.GetEnumerator()) {
        $command += ' -{0} "{1}"' -f $parameter.Key, $parameter.Value
    }
    $env:SEAMLY_NSIS_UNINSTALLER_COMMAND = $command
    Push-Location $stageDirectory
    try {
        & $MakeNsis '/DSEAMLY_SIGN_UNINSTALLER' 'seamly2d-installer.nsi'
        if ($LASTEXITCODE -ne 0) { throw "NSIS failed with exit code $LASTEXITCODE." }
    } finally {
        Pop-Location
        Remove-Item -LiteralPath Env:SEAMLY_NSIS_UNINSTALLER_COMMAND
    }
    $hashes['uninstall.exe'] = (Get-FileHash -LiteralPath $signedUninstaller -Algorithm SHA256).Hash
    & "$PSScriptRoot/sign-windows.ps1" -Path $installer @signingParameters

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
    Write-Output "Verified $($hashes.Count) signed payload files, including both apps, Xerces, and the uninstaller."
} finally {
    Remove-Item -LiteralPath Env:SEAMLY_TEMP_SIGNING_PASSWORD -ErrorAction SilentlyContinue
    Remove-Item -LiteralPath $scratchPath -Recurse -Force
}
