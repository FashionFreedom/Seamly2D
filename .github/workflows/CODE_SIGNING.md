# Windows code signing

Seamly uses Azure Artifact Signing Public Trust to sign Windows releases. GitHub Actions signs in to Azure with OpenID Connect (OIDC).

## Validate the publisher

1. Open the Seamly Azure subscription in the Azure portal.
2. Register the `Microsoft.CodeSigning` resource provider.
3. Create an Artifact Signing account. Select **Basic** and a supported region.
4. Assign **Artifact Signing Identity Verifier** to the company representative through **Access control (IAM)**.
5. Open **Identity validations**. Select **Organization → New identity → Public**.
6. Enter the official company name, address, business identifier, and website. Use the company’s current legal records.
7. Enter the representative’s name as shown on their government ID. Use their monitored company email address.
8. Enter a second email address on the same domain. Check the certificate subject preview and submit the request.
9. Follow the verification link from Microsoft. Complete any requests in **Action Required**.
10. When Azure shows **Completed**, create a **Public Trust** certificate profile for the validated organization.

See Microsoft’s [Artifact Signing quickstart](https://learn.microsoft.com/en-us/azure/artifact-signing/quickstart) and [role assignments](https://learn.microsoft.com/en-us/azure/artifact-signing/tutorial-assign-roles).

## Grant GitHub access to sign

1. Create a single-tenant Microsoft Entra app registration for Seamly2D release signing.
2. Add a federated credential for the GitHub repository and `develop` branch. Use these claims.

| Claim | Value |
| --- | --- |
| Issuer | `https://token.actions.githubusercontent.com` |
| Audience | `api://AzureADTokenExchange` |
| Subject | `repo:FashionFreedom/Seamly2D:ref:refs/heads/develop` |

Grant **Artifact Signing Certificate Profile Signer** to the app’s service principal. Scope the role to the Public Trust certificate profile.

See Microsoft’s [GitHub OIDC setup](https://github.com/Azure/artifact-signing-action/blob/main/docs/OIDC.md) and [profile role assignments](https://learn.microsoft.com/en-us/azure/artifact-signing/tutorial-assign-roles).

## Set the GitHub repository variables

Open **Settings → Secrets and variables → Actions → Variables**.

| Variable | Value |
| --- | --- |
| `AZURE_SIGNING_TENANT_ID` | Entra directory (tenant) ID |
| `AZURE_SIGNING_CLIENT_ID` | App registration application (client) ID |
| `AZURE_SIGNING_SUBSCRIPTION_ID` | Subscription ID for the signing account |
| `AZURE_SIGNING_ENDPOINT` | Regional HTTPS endpoint, such as `https://eus.codesigning.azure.net` |
| `AZURE_SIGNING_ACCOUNT` | Artifact Signing account name |
| `AZURE_SIGNING_PROFILE` | Public Trust certificate profile name |

## Test before publishing

1. Dispatch **CI** on `develop`. Clear **Publish the release after CI passes**.
2. Confirm that both Windows jobs sign and verify their artifacts.
3. Install the x64 artifact on Windows 11 with Smart App Control enabled.
4. Launch Seamly2D and SeamlyMe. Confirm that both apps open.

CI signs and verifies both apps and the bundled DLLs before NSIS packages them. NSIS signs the generated uninstaller before it adds it to the installer. CI signs the installer, extracts it, and checks the payload and uninstaller against the signed files. A signing error or file mismatch blocks publication. Pull requests and feature-branch test builds use temporary self-signing.
