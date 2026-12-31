param([Parameter(Mandatory=$true)][string]$Source)
$ErrorActionPreference='Stop'
$src=Join-Path $Source 'src'
$core=Get-Content -LiteralPath "$src/core.cpp" -Raw
$inputCpp=Get-Content -LiteralPath "$src/input.cpp" -Raw
if(!$core.Contains('kHookVersion = 0x002400;') -or $core.Contains('TheOne.h')){throw 'Use a fresh ViceHook 0.36.0 source copy.'}
function Replace-Once([string]$body,[string]$old,[string]$new){
    if($body.IndexOf($old) -lt 0 -or $body.IndexOf($old) -ne $body.LastIndexOf($old)){throw "Unexpected source: $old"}
    $body.Replace($old,$new)
}
$include='#include "../sdk/inc/main.h"'
$core=Replace-Once $core $include ($include+[char]10+'#include "TheOne.h"')
$inputCpp=Replace-Once $inputCpp $include ($include+[char]10+'#include "TheOne.h"')
$core=Replace-Once $core '    g_keyModule = moduleOf(reinterpret_cast<const void*>(h));' @'
    g_keyModule = moduleOf(reinterpret_cast<const void*>(h));
    const int mapped = one::event(g_keyModule, vk);
    if (!mapped) { g_keyModule = nullptr; return true; }
    if (mapped != vk) scan = static_cast<BYTE>(MapVirtualKeyW(mapped, MAPVK_VK_TO_VSC));
'@
$core=Replace-Once $core '        h(vk, 1, scan,' '        h(mapped, 1, scan,'
$core=Replace-Once $core '    auto send = [&](int vk, bool down) {' @'
    one::Keys physical{};
    for (int vk=1; vk<255; ++vk)
        physical[vk] = vk >= VK_GAMEPAD_A && vk <= VK_GAMEPAD_RIGHT_THUMBSTICK_LEFT
            ? (padHeld >> (vk - VK_GAMEPAD_A) & 1) != 0
            : (focus && keyDownRaw(vk)) || keyPressedPoll(vk);
    const bool wasOpen = one::active();
    one::frame(physical, focus && !consoleOpen(), g_hookKeys[VH_KEY_CONSOLE], g_hookKeys[VH_KEY_RELOAD]);
    const bool editing = wasOpen || one::active();
    if (!wasOpen && editing) vhLog("The One: menu open, %zu catalog groups",one::pages.size());
    if (editing) blockGameInput(VH_BLOCK_KEYBOARD | VH_BLOCK_PAD_NAV);
    auto send = [&](int vk, bool down) {
'@
$i=$core.IndexOf('        const bool down = vk >= VK_GAMEPAD_A')
$j=$core.IndexOf('        if (down == (g_keyWas[vk]',$i)
if($i -lt 0 -or $j -le $i){throw 'Keyboard loop not found'}
$core=$core.Remove($i,$j-$i).Insert($i,'        const bool down = physical[vk] != 0;'+[char]10)
$core=Replace-Once $core '        if (vk == g_hookKeys[VH_KEY_CONSOLE]) {' ('        if (editing) continue;'+[char]10+'        if (vk == g_hookKeys[VH_KEY_CONSOLE]) {')
$core=Replace-Once $core ('    if (consoleOpen())'+[char]10+'        for (int vk = 1; vk < 255; vk++)') ('    if (consoleOpen() || editing)'+[char]10+'        for (int vk = 1; vk < 255; vk++)')
$core=Replace-Once $core '    overlayEndFrame();' ('    one::draw();'+[char]10+'    overlayEndFrame();')
$core=Replace-Once $core '            FreeLibrary(p.module);' ('            one::forget(p.module);'+[char]10+'            FreeLibrary(p.module);')
$core=Replace-Once $core '    g_keyboard.push_back(handler);' ('    one::event(moduleOf(reinterpret_cast<const void*>(handler)), 1);'+[char]10+'    g_keyboard.push_back(handler);')
$inputCpp=Replace-Once $inputCpp '    if (vk <= 0 || vk >= 255 || stoodDown() || consoleOpen() || inputOwnerWithheld(moduleOf(_ReturnAddress()))) return FALSE;' @'
    HMODULE owner = moduleOf(_ReturnAddress());
    if (vk <= 0 || vk >= 255 || stoodDown() || consoleOpen() || inputOwnerWithheld(owner)) return FALSE;
    vk = one::poll(owner, vk);
    if (!vk) return FALSE;
'@
$inputCpp=Replace-Once $inputCpp '    if (inputOwnerWithheld(moduleOf(_ReturnAddress()))) memset(out, 0, sizeof(*out));' @'
    HMODULE owner = moduleOf(_ReturnAddress());
    if (inputOwnerWithheld(owner)) memset(out, 0, sizeof(*out));
    else one::controller(owner, *out);
'@
$inputCpp=Replace-Once $inputCpp '    const SHORT s = g_key(vk);' ('    if (vk>0 && vk<255) {'+[char]10+'        if (HMODULE owner=one::directOwner(moduleOf(caller))) {'+[char]10+'            vk=one::poll(owner,vk);'+[char]10+'            if (!vk || keyBlocked(vk)) return 0;'+[char]10+'        }'+[char]10+'    }'+[char]10+'    const SHORT s = g_key(vk);')
$inputCpp=Replace-Once $inputCpp '    if (r == ERROR_SUCCESS && state) padHoldCut(slot, state);' ('    if (r == ERROR_SUCCESS && state) padHoldCut(slot, state);'+[char]10+'    if (r == ERROR_SUCCESS && state) one::directPad(one::directOwner(moduleOf(_ReturnAddress())),state->Gamepad);')
Copy-Item -LiteralPath "$PSScriptRoot/TheOne.h" -Destination $src
[IO.File]::WriteAllText("$src/core.cpp",$core)
[IO.File]::WriteAllText("$src/input.cpp",$inputCpp)
foreach($hostName in 'visehost','shvihost'){
    $file=Join-Path $src "$hostName.cpp"
    $body=Get-Content -LiteralPath $file -Raw
    $inc='#include "core.h"'
    $body=Replace-Once $body $inc ($inc+[char]10+'#include "TheOne.h"')
    $body=Replace-Once $body '    if (!g_keyHandler) keyboardHandlerRegister(onKey), g_keyHandler = true;' ('    if (!g_keyHandler) keyboardHandlerRegister(onKey), g_keyHandler = true;'+[char]10+'    one::event(moduleOf(reinterpret_cast<const void*>(fn)), 1);')
    if($hostName -eq 'visehost'){
        $body=Replace-Once $body 'if (!guardKey(k.fn, k.user, key, up ? 0 : 1, mods))' 'if (const int mapped=one::event(k.module,key); mapped && !guardKey(k.fn, k.user, mapped, up ? 0 : 1, mods))'
    }else{
        $body=Replace-Once $body 'if (!guardKey(k.fn, key, up ? 0 : 1, k.user))' 'if (const int mapped=one::event(k.module,key); mapped && !guardKey(k.fn, mapped, up ? 0 : 1, k.user))'
    }
    [IO.File]::WriteAllText($file,$body)
}
Copy-Item -LiteralPath "$PSScriptRoot/Catalog.h","$PSScriptRoot/Hints.h","$PSScriptRoot/FixedKeys.h","$PSScriptRoot/Edit.h","$PSScriptRoot/Languages.inc" -Destination $src
$file=Join-Path $src 'keyclaims.cpp'
$body=Get-Content -LiteralPath $file -Raw
$body=Replace-Once $body $include ($include+[char]10+'#include "TheOne.h"')
$body=Replace-Once $body '    g_claims.push_back(c);' ('    g_claims.push_back(c);'+[char]10+'    one::claim(c.id,c.module,c.owner,c.label,c.keys);')
$body=Replace-Once $body 'VH_API void inputRelease(int id) {' ('VH_API void inputRelease(int id) {'+[char]10+'    one::release(id);')
$body=Replace-Once $body 'void inputClaimsDrop(HMODULE module) {' ('void inputClaimsDrop(HMODULE module) {'+[char]10+'    one::release(0,module);')
[IO.File]::WriteAllText($file,$body)
