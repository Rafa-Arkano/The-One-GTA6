$ErrorActionPreference='Stop'
Set-Location $PSScriptRoot
$compiler=Join-Path $env:WINDIR 'Microsoft.NET\Framework64\v4.0.30319\csc.exe'
& $compiler /nologo /resource:ingame\Languages.inc,Languages.inc /target:exe /out:Tests.exe Tests.cs Binding.cs TheOne.cs /main:Tests
if($LASTEXITCODE){throw 'Test compilation failed'}
& .\Tests.exe
if($LASTEXITCODE){throw 'Tests failed'}
& $compiler /nologo /resource:ingame\Languages.inc,Languages.inc /optimize+ /target:winexe /out:TheOne.exe TheOne.cs Binding.cs
if($LASTEXITCODE){throw 'Compilation failed'}
