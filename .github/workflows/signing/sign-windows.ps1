param(
    [Parameter(Mandatory)]
    [string]$Path,
    [Parameter(Mandatory)]
    [string]$Java,
    [Parameter(Mandatory)]
    [string]$JsignJar,
    [string]$SignedCopy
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

$signingArguments = @('-jar', $JsignJar, '--alg', 'SHA-256',
    '--storetype', 'TRUSTEDSIGNING', '--keystore', $env:AZURE_SIGNING_ENDPOINT,
    '--alias', "$env:AZURE_SIGNING_ACCOUNT/$env:AZURE_SIGNING_PROFILE",
    '--storepass', 'env:AZURE_SIGNING_ACCESS_TOKEN')

foreach ($file in $files) {
    $signature = Get-AuthenticodeSignature -LiteralPath $file.FullName
    if ($signature.Status -eq 'NotSigned' -or $signature.SignatureType -eq 'Catalog') {
        & $Java @signingArguments $file.FullName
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
if ($SignedCopy) {
    Copy-Item -LiteralPath $target.FullName -Destination $SignedCopy
}
