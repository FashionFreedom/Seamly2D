# Windows code signing

Seamly uses Jsign and AWS KMS to sign Windows release artifacts. GitHub Actions assumes an AWS IAM role through OpenID Connect (OIDC).

## Set up AWS and the certificate

1. Confirm that your certificate authority supports issuance for an AWS KMS key.
2. Create an asymmetric RSA KMS key for signing. Use the key size and validation process that the certificate authority requires.
3. Obtain a publicly trusted code signing certificate for that key. Keep the leaf and intermediate certificates in PEM format.
4. Configure an IAM role for GitHub Actions. Restrict its OIDC trust to the audience and subject below.

| Claim | Value |
| --- | --- |
| token.actions.githubusercontent.com:aud | sts.amazonaws.com |
| token.actions.githubusercontent.com:sub | repo:FashionFreedom/Seamly2D:ref:refs/heads/develop |

Grant the role access to the signing key in IAM and the KMS key policy. Limit kms:DescribeKey and kms:Sign to the signing key ARN. Jsign also documents kms:ListKeys, which AWS requires on resource *.

See [GitHub's AWS OIDC guide](https://docs.github.com/en/actions/how-tos/secure-your-work/security-harden-deployments/oidc-in-aws) and the [Jsign AWS KMS guide](https://ebourg.github.io/jsign/#example-awskms).

## Set the GitHub repository variables

Open **Settings → Secrets and variables → Actions → Variables**.

| Variable | Value |
| --- | --- |
| WINDOWS_SIGNING_AWS_ROLE_ARN | ARN of the IAM role that can sign releases |
| WINDOWS_SIGNING_AWS_REGION | AWS region of the KMS key |
| WINDOWS_SIGNING_KMS_KEY_ID | KMS key ID or alias, such as alias/seamly-windows-signing |
| WINDOWS_SIGNING_CERTIFICATE_PEM | Public PEM certificate chain, with the leaf certificate first |

## Publish releases while the certificate is pending

Set `WINDOWS_SIGNING_ALLOW_SELF_SIGNED` to `true` to publish while the public certificate is pending. The Windows release notes identify the temporary signature and explain that Smart App Control can block the build.

CI generates a temporary certificate for each Windows build that uses self-signing. The job verifies the signature against that certificate. It does not add the certificate to Windows trust stores.

Set `WINDOWS_SIGNING_CERTIFICATE_PEM` when the issuer delivers the certificate. The release build then uses AWS KMS. Remove `WINDOWS_SIGNING_ALLOW_SELF_SIGNED` after the signed CI test passes.

## Test before publishing

1. Dispatch **CI** on develop. Clear **Publish the release after CI passes**.
2. Confirm that both Windows jobs sign and verify their artifacts.
3. Install the x64 artifact on Windows 11 with Smart App Control enabled.
4. Launch Seamly2D and SeamlyMe. Confirm that both apps open.

The CI workflow signs scheduled and manual builds on develop. Pull requests use self-signing. CI extracts the finished installer and compares each packaged executable and DLL with the signed file. A signing error or a file mismatch blocks publication.
