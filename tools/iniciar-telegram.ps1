$ErrorActionPreference='Stop'
$root=Split-Path $PSScriptRoot
$encrypted=(Get-Content -Raw (Join-Path $root 'data/telegram-token.dpapi')).Trim()
$env:CURUPIRA_TELEGRAM_TOKEN=[Net.NetworkCredential]::new('',(ConvertTo-SecureString -String $encrypted)).Password
$env:CURUPIRA_TELEGRAM_CHAT=(Get-Content -Raw (Join-Path $root 'data/telegram-chat.txt')).Trim()
& "$env:USERPROFILE\.platformio\penv\Scripts\python.exe" (Join-Path $PSScriptRoot 'telegram_wisdom.py')
