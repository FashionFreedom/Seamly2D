param(
    [Parameter(Mandatory)]
    [string]$Path,
    [Parameter(Mandatory)]
    [string]$JsignJar,
    [Parameter(Mandatory)]
    [string]$CertificateChain
)

$ErrorActionPreference = 'Stop'

$target = Get-Item -LiteralPath $Path
$files = @($target)
if ($target.PSIsContainer) {
    $files = @(Get-ChildItem -LiteralPath $target.FullName -Recurse -File |
        Where-Object { $_.Extension -in '.exe', '.dll' })
}
if ($files.Count -eq 0) {
    throw "No Windows binaries found in $Path."
}

$signingArguments = @(
    '-jar', $JsignJar
    '--storetype', 'AWS'
    '--keystore', $env:AWS_REGION
    '--alias', $env:WINDOWS_SIGNING_KMS_KEY_ID
    '--certfile', $CertificateChain
    '--alg', 'SHA-256'
    '--tsmode', 'RFC3161'
    '--tsaurl', 'http://timestamp.digicert.com'
)

foreach ($file in $files) {
    $signature = Get-AuthenticodeSignature -LiteralPath $file.FullName
    if ($signature.Status -eq 'NotSigned') {
        & java @signingArguments $file.FullName
        if ($LASTEXITCODE -ne 0) {
            throw "Jsign failed for $($file.FullName)."
        }
        $signature = Get-AuthenticodeSignature -LiteralPath $file.FullName
        if (-not $signature.TimeStamperCertificate) {
            throw "The signature for $($file.FullName) has no timestamp."
        }
    }
    if ($signature.Status -ne 'Valid') {
        throw "Signature verification failed for $($file.FullName): $($signature.Status)."
    }
}

Write-Output "Verified $($files.Count) Windows signatures in $Path."
