# Runs the two games on the Windows 7 test machine for docs/comparison.md.
#
# It reads numbered command files from `cmd\` next to this script and writes
# logs and screenshots to `out\`. It only knows the commands in Agent.Execute,
# and only clicks or types into the game it started. Close the window to stop.
#
# Must work with PowerShell 2.0, whose Add-Type compiles C# 2.
$ErrorActionPreference = 'Stop'
$shared = Split-Path -Parent $MyInvocation.MyCommand.Path
$local = Join-Path $env:USERPROFILE 'kawai-test'
$source = [IO.File]::ReadAllText((Join-Path $shared 'agent.cs'))
Add-Type -TypeDefinition $source -ReferencedAssemblies 'System.Drawing', 'System.Windows.Forms'  # PowerShell 2.0 adds System itself
[Agent]::Run($shared, $local)
