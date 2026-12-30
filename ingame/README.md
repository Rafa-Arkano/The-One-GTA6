# The One 1.0.0-alpha.1 · in-game edition

**Rafa-Arkano** · One to rule them all.

Experimental fork of [ViceHook 0.36.0](https://github.com/0x000NULL/vicehook/tree/fff999e942b24118bc78e134df35dad3e30047b2) by Ethan Aldrich. Windows x64, single-player offline only. This package replaces ViceHook.dll with a modified build. It is unsigned and has not been validated in a running GTA VI session. Keep a separate backup of your mods and saves. Do not mix loader versions.

## Install / Instalar

Extract the ZIP outside the mods directory. Close the game. In PowerShell from the extracted directory, replace the example path with the folder containing the official ViceHook.dll. The installer only accepts the exact upstream release binary. Check is read-only. Restore puts the original back and retains your rules.

Extrae el ZIP fuera de mods y cierra el juego. En PowerShell, desde la carpeta extraída, sustituye la ruta por la carpeta de tu ViceHook.dll original. Ejecuta primero la comprobación y luego la instalación. La tercera línea sirve para desinstalar. No fuerces otra versión.

~~~powershell
.\Install.ps1 -Mods 'D:\Games\GTA VI\mods' -Check
.\Install.ps1 -Mods 'D:\Games\GTA VI\mods'
.\Install.ps1 -Mods 'D:\Games\GTA VI\mods' -Restore
~~~

If loading fails, close the game and restore before trying again. Manual recovery with the game closed: move the experimental DLL out of mods and rename ViceHook.original-TheOne.bak to ViceHook.dll. Keep the original backup until you have verified restoration.

## In-game controls / Controles en partida

| Task / Acción | Keyboard | Gamepad |
| --- | --- | --- |
| Open or close / Abrir o cerrar | Ctrl + F7 | View + D-pad Up |
| Select plugin / Elegir mod | Up / Down | D-pad Up / Down |
| Select rule / Elegir regla | Left / Right | D-pad Left / Right |
| Assign / Asignar | Enter | A |
| Delete rule / Borrar regla | Delete | Y |
| Cancel capture / Cancelar captura | Escape | View + D-pad Up closes menu |

Select the plugin, start assignment, tap its **original** control, release, then tap the **new** control. Use one device family per rule. Example: original F4, then F9, displays F9 > F4. The selected plugin receives F4 when you press F9. Its former F4 input is suppressed. Other plugins can still use F4. Any previous use of F9 in the selected plugin is hidden until you delete the rule. Rules are stored beside the DLL in TheOne.ini and apply immediately. Close the game before editing or removing that file.

Elige un mod, pulsa Enter o A, pulsa y suelta el control **original** y después pulsa el **nuevo**. Una regla F9 > F4 hace que ese mod reciba F4 cuando pulses F9. En ese mod, F4 dejará de activar la acción y se ocultará la función anterior de F9. Los otros mods conservan F4. La partida no se pausa. Usa el menú en un lugar seguro. Los botones no bloqueados pueden llegar al juego.

## Scope of the alpha

- Manual routing per module filename. The list comes from input registration and polling. It does not infer a command name from a binary. Modules with the same filename or scripts sharing one host may share rules.
- ViceHook keyboard events, keyIsDown and getPadState. VISE and ScriptHook VI callbacks hosted by this build. Eligible keyboard and XInput reads already routed through ViceHook for registered plugins or DLL/ASI files under its mods directory.
- Other loaders, independent input paths, raw HID, native game actions, axes, concurrent chords, cross-device translation and plugins outside these paths are not covered. A module can mix supported and unsupported input paths. Ctrl, Escape, F7 and loader shortcuts are reserved. Display and capture are in Spanish.
- Game or launcher updates may replace this build. Revert before upgrading. Keep LICENSE and NOTICE.md when redistributing. This fork changes input routing and overlay behavior. Third-party rights remain with their authors.
- Offline tests exercised two fixture modules with fixed F4 handlers, key press/release, isolation, controller routing, persistence, conflicts and deletion. The loader's 353 exported names and ordinals matched the upstream DLL. The install/restore test used a copy. Real gameplay and physical controllers still require validation.

## Source and verification

Use a fresh source copy at the commit above, with LF line endings. Run ingame/integrate.ps1 -Source <path> from this repository in PowerShell 7. Build the ViceHook target in Release x64 using the upstream build system. The published binary used MSVC 19.51 and the upstream source list with generated headers. Install.ps1 pins the published binary, so locally rebuilt files have a different hash.

For the isolated tests run the following in a fresh writable directory in an x64 Visual Studio developer prompt, with the three C++ sources from ingame. Use a new directory name for each run.

~~~bat
cl /std:c++17 /EHsc /MT /LD Fixture.cpp /Fe:Example.dll
copy Example.dll Other.asi
cl /std:c++17 /EHsc /MT /DNOMINMAX Tests.cpp /Fe:OneTest.exe
OneTest.exe trial "%CD%\Example.dll" "%CD%\Other.asi"
~~~
