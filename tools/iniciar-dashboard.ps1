param([ValidateSet("firebase","usb")][string]$Transporte="firebase")
$env:CURUPIRA_TRANSPORT=$Transporte
$root=Split-Path $PSScriptRoot
$secret=Get-Content -Raw (Join-Path $root 'data/firebase-token.dpapi')
$env:CURUPIRA_RTDB_TOKEN=[Net.NetworkCredential]::new('',(ConvertTo-SecureString -String ($secret.Trim()))).Password
& "$env:USERPROFILE\.platformio\penv\Scripts\python.exe" (Join-Path $PSScriptRoot 'dashboard_usb.py')

