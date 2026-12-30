# The One 1.0.0-alpha.2 · in-game edition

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
| Select action / Elegir acción | Left / Right | D-pad Left / Right |
| Assign / Asignar | Enter | A |
| Delete rule / Borrar regla | Delete | Y |
| Cancel capture / Cancelar captura | Escape | View + D-pad Up closes menu |

Choose a plugin and an action. Press Enter or A, then **only the new key or button**. The current binding updates immediately. To reset that mapping, use Delete or Y. Reopen the menu to rescan. The game keeps running and may receive some inputs. Rules are stored beside the DLL in TheOne.ini.

Elige un mod y una acción. Pulsa Enter o A y después **solo la nueva tecla o botón**. El control actual se actualiza al instante. Supr o Y restaura la asignación. Al volver a abrir el menú se actualiza el catálogo. La partida sigue en marcha y puede recibir algunos botones. Usa el menú en un lugar seguro.

## How discovery works / Cómo se detectan las acciones

- **Activo** means a module has registered or queried a supported input path. **Detectado** means a file or configuration was found. A detected file alone is not evidence that the game loaded it.
- **Declarado** shows an input claim made through ViceHook. **Config** shows a candidate from a simple INI, CFG, TOML or JSON field. **Lua** shows a literal vh.hotkey declaration. **Perfil** reads a supported Homestead setting. **Guia** indicates a documented default. A config, guide or script can differ from runtime behavior.
- **Consulta sin nombre** is a key queried by the module. Its purpose is unknown. Applications polling more than 48 distinct keys do not get this fallback list. A compiled event handler can receive every key without revealing which one it uses.
- **Sin asignar**, **Auto**, unsupported combinations, reserved controls and disabled gamepads may be read-only. F2 retains optional manual capture. Rules translate one physical input for the whole module. Multiple commands using the same input inside that module change together. Shared script hosts and equal filenames cannot always be separated.
- **Detectado** indica que existe un archivo. Solo los módulos **activos** con entrada compatible y control simple admiten cambios directos. Las filas de configuración o guía pueden diferir de lo que usa el juego. Una consulta sin nombre no revela la función que ejecuta la tecla. Las acciones de un mismo módulo que comparten control cambian juntas.
- The scanner reads the mods tree to eight nested levels and skips links, common data folders and configuration files above 2 MiB. It also checks the adjacent bindings.ini and intimacy-keys.ini. No newly found DLL or script is executed by the scanner.
- Mod authors can provide a companion file such as Example.asi.theone.ini for Example.asi with a [Keyboard] section containing OpenMap=F4 and a [Gamepad] section containing OpenMap=RB. Use actual original controls. This labels existing controls, it cannot create an input path that the module does not support.

## Scope of the alpha

- ViceHook keyboard events, keyIsDown and getPadState. VISE and ScriptHook VI callbacks hosted by this build. Eligible keyboard and XInput reads already routed through ViceHook for registered plugins or DLL/ASI files under its mods directory.
- Other loaders, independent input paths, raw HID, native game actions, axes, concurrent chords, cross-device translation and plugins outside these paths are not covered. A module can mix supported and unsupported input paths. Ctrl, Escape, F7 and loader shortcuts are reserved. Display and capture are in Spanish.
- Game or launcher updates may replace this build. Revert before upgrading. Keep LICENSE and NOTICE.md when redistributing. This fork changes input routing and overlay behavior. Third-party rights remain with their authors.
- Offline tests exercised two fixture modules with fixed F4 handlers, key press/release, isolation, controller routing, persistence, conflicts and deletion. The loader's 353 exported names and ordinals matched the upstream DLL. The install/restore test used a copy. Real gameplay and physical controllers still require validation.

## Source and verification

Use a fresh source copy at the commit above, with LF line endings. Run ingame/integrate.ps1 -Source <path> from this repository in PowerShell 7. Build the ViceHook target in Release x64 using the upstream build system. The published binary used MSVC 19.51 and the upstream source list with generated headers. Install.ps1 pins the published binary, so locally rebuilt files have a different hash.

For the isolated tests run the following in a fresh writable directory in an x64 Visual Studio developer prompt, with Tests.cpp, Fixture.cpp, Catalog.h and TheOne.h from ingame. Use a new directory name for each run.

~~~bat
cl /std:c++17 /EHsc /MT /LD Fixture.cpp /Fe:Example.dll
copy Example.dll Other.asi
cl /std:c++17 /EHsc /MT /DNOMINMAX Tests.cpp /Fe:OneTest.exe
OneTest.exe trial "%CD%\Example.dll" "%CD%\Other.asi"
~~~
