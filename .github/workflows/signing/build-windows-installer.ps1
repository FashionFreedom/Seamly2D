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
    $signingParameters = @{ JsignJar = $JsignJar }
    if ($env:SIGN_WINDOWS_WITH_AWS -eq 'true') {
        $chain = Join-Path $scratchPath 'windows-signing-chain.pem'
        Set-Content -LiteralPath $chain -Value $env:WINDOWS_SIGNING_CERTIFICATE_PEM -Encoding ascii
        $signingParameters.CertificateChain = $chain
    } else {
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

    # Sign the staged files before NSIS embeds them.
    Push-Location $stageDirectory
    try {
        & $MakeNsis 'seamly2d-installer.nsi'
        if ($LASTEXITCODE -ne 0) { throw "NSIS failed with exit code $LASTEXITCODE." }
    } finally {
        Pop-Location
    }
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
    Write-Output "Verified $($hashes.Count) signed payload files in the finished installer, including both apps and Xerces."
} finally {
    Remove-Item -LiteralPath Env:SEAMLY_TEMP_SIGNING_PASSWORD -ErrorAction SilentlyContinue
    Remove-Item -LiteralPath $scratchPath -Recurse -Force
}
