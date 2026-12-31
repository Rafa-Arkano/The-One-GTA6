param([Parameter(Mandatory=$true)][string]$Mods,[switch]$Restore,[switch]$Check)
$ErrorActionPreference='Stop'
$original='89F57942E101234732946901A0F1A494D11836335D24A78BF91E06B7D124819A'
$candidate='37E23938E11E41819D21877971E58666B053DF9AF6ABBE4DB1E5820088B12BD1'
$dir=Get-Item -LiteralPath $Mods
if(!$dir.PSIsContainer -or ($dir.Attributes -band [IO.FileAttributes]::ReparsePoint)){throw 'Choose the real mods directory.'}
$live=Join-Path $dir.FullName 'ViceHook.dll'
$backup=Join-Path $dir.FullName 'ViceHook.original-TheOne.bak'
$package=Join-Path $PSScriptRoot 'ViceHook.dll'
function Confirm-OneFile($path,$expected){
    $item=Get-Item -LiteralPath $path
    if(($item.Attributes -band [IO.FileAttributes]::ReparsePoint) -or (Get-FileHash -LiteralPath $path).Hash -ne $expected){throw "Unexpected file. No changes made: $path"}
}
if($Restore){
    Confirm-OneFile $live $candidate
    Confirm-OneFile $backup $original
}else{
    Confirm-OneFile $live $original
    Confirm-OneFile $package $candidate
    if(Test-Path -LiteralPath $backup){throw "Existing backup: $backup"}
}
if($Check){Write-Output 'Compatible. No changes made.';return}
if(Get-Process -Name 'vodka*','GTA6*','GTAVI*','larp*','darner*' -ErrorAction SilentlyContinue){throw 'Close the game first.'}
if($Restore){
    $removed=Join-Path $dir.FullName ([guid]::NewGuid().ToString()+'.tmp')
    [IO.File]::Replace($backup,$live,$removed)
    Confirm-OneFile $removed $candidate
    [IO.File]::Delete($removed)
    Confirm-OneFile $live $original
    Write-Output 'Restored original ViceHook. TheOne.ini was preserved.'
}else{
    $stage=Join-Path $dir.FullName ([guid]::NewGuid().ToString()+'.tmp')
    [IO.File]::Copy($package,$stage,$false)
    try{
        Confirm-OneFile $stage $candidate
        Confirm-OneFile $live $original
        [IO.File]::Replace($stage,$live,$backup)
    }finally{if([IO.File]::Exists($stage)){[IO.File]::Delete($stage)}}
    Confirm-OneFile $live $candidate
    Confirm-OneFile $backup $original
    Write-Output 'The One installed. Ctrl+F7 in gameplay. Use -Restore to undo.'
}
