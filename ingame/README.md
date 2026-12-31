# The One 1.0.0-rc.3 · in-game edition

**Rafa-Arkano** · One to rule them all.

Experimental fork of [ViceHook 0.36.0](https://github.com/0x000NULL/vicehook/tree/fff999e942b24118bc78e134df35dad3e30047b2) by Ethan Aldrich. Windows x64, single-player offline only. This package replaces ViceHook.dll with a modified build. It is unsigned. Restore a previous experimental installation using its own installer before upgrading. Keep a separate backup of your mods and saves. Do not mix loader versions.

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
| Search / Buscar | Ctrl + F or F5 | LB |
| Next profile / Siguiente perfil | Ctrl + P or F8 | RB |
| Language / Idioma | F6 | Menu |
| Select plugin / Elegir mod | Up / Down | D-pad Up / Down |
| Select action / Elegir acción | Left / Right | D-pad Left / Right |
| Assign / Asignar | Enter | A |
| Edit file / Editar archivo | F3 | X |
| Delete rule / Borrar regla | Delete | Y |
| Cancel capture / Cancelar captura | Escape | View + D-pad Up closes menu |

With the menu open, press F6 or the gamepad Menu button while browsing to cycle through Español, English, Русский, 简体中文, Português (BR), Français, Deutsch, Italiano, 日本語, 한국어, Polski and Türkçe. Windows UI language is used initially, with English as fallback. The choice is saved in TheOne.ini. This shortcut is inactive during capture.

Con el menú abierto, pulsa F6 o Menu en el mando para cambiar de idioma mientras navegas. Se guarda en TheOne.ini.

The footer follows the last input device and the current step. Up/down changes the mod and left/right moves through the actions. Press Enter or A, then **only the new key or button**. The current binding updates immediately. To reset that mapping, use Delete or Y. Reopen the menu to rescan. The game keeps running and may receive some inputs. Rules are stored beside the DLL in TheOne.ini.

La ayuda inferior cambia según el dispositivo y el paso actual. Usa ↑ ↓ para cambiar de mod y ← → para recorrer sus acciones. La franja blanca marca la acción seleccionada. Pulsa Enter o A y después **solo la nueva tecla o botón**. Si el menú pide guardar un archivo, revisa el nuevo valor antes de confirmar. Los cambios directos se aplican al instante. Supr o Y restaura la asignación. Al volver a abrir el menú se actualiza el catálogo. La partida sigue en marcha y puede recibir algunos botones. Usa el menú en un lugar seguro.

## RC3 · Search, overlaps and profiles / Búsqueda, coincidencias y perfiles

- **Ctrl + F / F5 / LB** opens search across mods, action names and current values. Type the name or key, use up/down and Enter/A to jump to the action. On a controller use left/right to pick a Latin letter or digit, X to append and Y to erase. Esc/B cancels. Keyboard search uses direct characters from the current layout. IME composition is unavailable.
- **Ctrl + P / F8 / RB** cycles through three persistent sets of live mappings. A keeps your previous assignments, B and C start empty. TheOne.ini stores the active profile and its rules. Changes made to mod files with F3/X are shared across profiles. Switch with controls released.
- An orange notice shows the first other mod with the same effective key, button or combination for the selected action. This can be intentional. The comparison skips disabled gamepad bindings and cannot tell whether actions are active at the same time. It does not change settings automatically.
- **Ctrl + F / F5 / LB** busca mods, acciones y controles. Escribe y elige con arriba/abajo y Enter/A. En mando selecciona caracteres con izquierda/derecha, añade con X y borra con Y. Esc/B cancela.
- **Ctrl + P / F8 / RB** alterna entre tres perfiles de reasignación. A mantiene tus reglas anteriores. Las ediciones de archivos con F3/X afectan a todos los perfiles. El aviso naranja indica una posible coincidencia con otro mod. No se bloquea el uso compartido.

## Editing from the overlay / Edición desde el menú

**Enter / A** remaps the selected input for that module. For a registered combination, select a component first. A rule applies to every action using that input in the same module. Use Delete / Y to remove a rule. F2 is available for manual capture.

**F3 / X** changes the underlying field when the row has an editable source. The editor also offers this mode when a simple runtime remap is unavailable. Press and release a key or chord, or choose from a list with left and right. Confirm with Enter / A. Esc cancels. A file change may need a restart. Some mods rewrite their files on exit and some launchers enforce their own defaults. The gamepad toggle does not add controller support to a keyboard-only build.

**Enter / A** cambia la entrada del módulo. En una combinación declarada, selecciona primero la parte que quieres cambiar. Todas las acciones que compartan esa entrada dentro del módulo se verán afectadas.

**F3 / X** edita el valor en el archivo si existe un campo compatible. Pulsa y suelta la combinación, o elige una opción con izquierda y derecha. Confirma con Enter / A. Esc cancela. Si el perfil desactiva el mando, revisa su opción de activación. Puede hacer falta reiniciar. El mod o su lanzador podrían restaurar sus valores al cerrar o arrancar.

Each confirmed file change creates a sibling .TheOne-*.bak copy. To undo, close the game and restore the desired backup over the original file. Uninstalling the DLL does not undo separate file edits. Never share backups of personal configs. Review numeric codes against the mod documentation before saving.

Cada edición de archivo confirmada crea una copia .TheOne-*.bak al lado del original. Para deshacerla, cierra el juego y recupera la copia deseada sobre el archivo original. Desinstalar la DLL conserva los cambios de configuración.

## How discovery works / Cómo se detectan las acciones

- **Activo** means a module has registered or queried a supported input path. **Detectado** means a file or configuration was found. A detected file alone is not evidence that the game loaded it.
- **Declarado** shows an input claim made through ViceHook. **Config** shows a candidate from a simple INI, CFG, TOML or JSON field. **Lua** shows a literal vh.hotkey declaration. **Perfil** reads a supported Homestead setting. **Guia** indicates a documented default. A config, guide or script can differ from runtime behavior.
- **Consulta sin nombre** is a key queried by the module. Its purpose is unknown. Applications polling more than 48 distinct keys do not get this fallback list. A compiled event handler can receive every key without revealing which one it uses.
- **VK DLL/ASI** is a candidate from a fixed virtual-key argument immediately before a supported x64 import call to GetAsyncKeyState or ViceHook keyIsDown. The scanner reads local files without executing them. DLL/ASI mappings can be saved before activation. They take effect only for input routed by this loader. A key query may be incidental. Dynamic dispatch, full controller state reads, alternate compiler patterns and context-dependent logic can hide inputs. No guessing of command names.
- **VK DLL/ASI** identifica una consulta fija de teclado o ratón en un módulo x64. Puede ser una comprobación interna. Si el mod no comunica el nombre, aparecerá como entrada sin nombre. No se modifica la DLL ni el ASI.
- **Indicio DLL/ASI** means a readable prompt in a local binary suggested an action. **Campo DLL/ASI** means an embedded settings name was found. Neither is evidence that the binding is active. The reader checks printable ASCII and simple UTF-16LE prompts in MZ files up to 64 MiB. It never executes a discovered binary. Empty or outdated prompts, runtime-generated names, direct hardware input and internal-only branches may be impossible to identify. Use a companion file for reliable labels.
- **Indicio DLL/ASI** y **Campo DLL/ASI** identifican textos y nombres de ajustes encontrados en los archivos. Pueden corresponder a otra versión o contexto. Algunos campos de mando de OStimGTA se presentan aunque no existan aún en el INI. Solo se insertan al confirmar. No se conoce su valor por defecto si el mod no lo expone.
- Config editing covers simple fields in INI, CFG, TOML and JSON plus literal Lua hotkeys. A combination or alternative list in a field is replaced in full. Formats differ and the editor cannot validate every mod's grammar. Some controls are still read-only. F2 retains optional manual capture. Rules translate one physical input for the whole module. Multiple commands using the same input inside that module change together. Shared script hosts and equal filenames cannot always be separated.
- **Detectado** indica que existe un archivo. Las reglas guardadas para DLL/ASI detectadas solo se aplican cuando el módulo usa una vía de entrada compatible. Las filas de configuración o guía pueden diferir de lo que usa el juego. Una consulta sin nombre no revela la función que ejecuta la tecla. Las acciones de un mismo módulo que comparten control cambian juntas.
- The scanner reads the mods tree to eight nested levels and skips links, common data folders and configuration files above 2 MiB. It also checks the adjacent bindings.ini and intimacy-keys.ini. No newly found DLL or script is executed by the scanner.
- Mod authors can provide a companion file such as Example.asi.theone.ini for Example.asi with a [Keyboard] section containing OpenMap=F4 and a [Gamepad] section containing OpenMap=RB. Use actual original controls. This labels existing controls, it cannot create an input path that the module does not support.

## Coverage

- ViceHook keyboard events, keyIsDown and getPadState. VISE and ScriptHook VI callbacks hosted by this build. Eligible keyboard and XInput reads already routed through ViceHook for registered plugins or DLL/ASI files under its mods directory.
- Other loaders, independent input paths, raw HID, native game actions, axes, arbitrary synthetic chords, cross-device translation and plugins outside these paths are not covered. A module can mix supported and unsupported input paths. Ctrl, Escape, F7 and loader shortcuts are reserved. The interface supports twelve languages. Names supplied by mods and binding syntax can remain in their original language.
- Game or launcher updates may replace this build. Revert before upgrading. Keep the MIT notices for [The One](../LICENSE) and ViceHook, plus NOTICE.md for third-party terms. This fork changes input routing and overlay behavior. Third-party rights remain with their authors.
- Offline tests exercised two fixture modules with fixed F4 handlers, key press/release, isolation, controller routing, persistence, conflicts and deletion. The loader's 353 exported names and ordinals matched the upstream DLL. The install/restore test used a copy. In a gameplay test before the visual refresh, the overlay opened with nine groups and the tester navigated mods and actions. The refreshed layout, physical controller behavior and end-to-end rebinding still require in-game validation.

## Source and verification

Use a fresh source copy at the commit above, with LF line endings. Run ingame/integrate.ps1 -Source <path> from this repository in PowerShell 7. Build the ViceHook target in Release x64 using the upstream build system. The published binary used MSVC 19.51 and the upstream source list with generated headers. Install.ps1 pins the published binary, so locally rebuilt files have a different hash.

For the isolated tests run the following in a fresh writable directory in an x64 Visual Studio developer prompt, with Tests.cpp, Fixture.cpp, Catalog.h, FixedKeys.h, Hints.h, Edit.h, Languages.inc and TheOne.h from ingame. Use a new directory name for each run.

~~~bat
cl /std:c++17 /EHsc /MT /LD Fixture.cpp /Fe:Example.dll
copy Example.dll Other.asi
cl /std:c++17 /EHsc /MT /DNOMINMAX Tests.cpp /Fe:OneTest.exe
OneTest.exe trial "%CD%\Example.dll" "%CD%\Other.asi"
~~~
