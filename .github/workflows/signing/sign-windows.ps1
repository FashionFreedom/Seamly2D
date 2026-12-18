param(
    [Parameter(Mandatory)]
    [string]$Path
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

$accessToken = & gcloud auth print-access-token
if ($LASTEXITCODE -ne 0 -or -not $accessToken) {
    throw 'Google Cloud did not provide a signing access token.'
}
if ($env:GITHUB_ACTIONS -eq 'true') {
    Write-Output "::add-mask::$accessToken"
}

$keyRing = "projects/$env:SEAMLY_SIGNING_PROJECT_ID/locations/$env:SEAMLY_SIGNING_LOCATION/keyRings/$env:SEAMLY_SIGNING_KEYRING_NAME"
$signingArguments = @(
    '-jar', (Join-Path $PSScriptRoot 'jsign.jar')
    '--storetype', 'GOOGLECLOUD'
    '--storepass', $accessToken
    '--keystore', $keyRing
    '--alias', $env:SEAMLY_SIGNING_KEY_NAME
    '--certfile', (Join-Path $PSScriptRoot 'codesign-chain.pem')
    '--alg', 'SHA-256'
    '--tsaurl', 'http://timestamp.sectigo.com'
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
