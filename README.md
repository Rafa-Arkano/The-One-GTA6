# The One — GTA VI Mod Keybind Editor

**One to rule them all.** By [Rafa-Arkano](https://github.com/Rafa-Arkano).

## In-game menu · 1.0 RC3

**[Download RC3 for Windows x64](https://github.com/Rafa-Arkano/The-One-GTA6/releases/tag/v1.0.0-rc.3)** · [Installation and controls / Instalación y controles](ingame/README.md) · [For mod sites](DISTRIBUTION.md) · [Report a missing binding](https://github.com/Rafa-Arkano/The-One-GTA6/issues)

Browse detected GTA VI mod actions and change supported keyboard and controller bindings in the game. Press **F6** or **Menu** on the controller while browsing to change language. Both apps follow Windows on first use and fall back to English. Each remembers its own selection. Mod-supplied names and file values are preserved.

![The One menu preview with keyboard shortcuts and alternate bindings](ingame/preview.png)

*Preview rendered outside the game using the menu drawing code.*

[Español](ingame/preview-es.png) · [English](ingame/preview.png) · [Русский](ingame/preview-ru.png) · [简体中文](ingame/preview-zh.png) · [Português (BR)](ingame/preview-pt.png) · [Français](ingame/preview-fr.png) · [Deutsch](ingame/preview-de.png) · [Italiano](ingame/preview-it.png) · [日本語](ingame/preview-ja.png) · [한국어](ingame/preview-ko.png) · [Polski](ingame/preview-pl.png) · [Türkçe](ingame/preview-tr.png)

Open with **Ctrl + F7** or **View + D-pad Up**. Use **↑ ↓** to switch mods and **← →** to select an action. Press **Enter / A** to reassign a control or **F3 / X** to edit a supported configuration field with a backup.

**[Search](ingame/preview-search.png)** with Ctrl + F, F5 or LB. Search by mod, action or key. Use **Ctrl + P, F8 or RB** to switch mapping profiles A/B/C. Profile A keeps existing rules. File edits apply to all profiles. An orange warning identifies a possible overlap with another mod.

**DLL and ASI discovery** also recognizes some fixed keyboard and mouse queries in local x64 plugins. You can save a rule before a plugin starts using a supported input path. A detected input does not establish its purpose. The scanner never loads or edits a discovered executable.

**Offline single-player only.** RC3 replaces the original ViceHook 0.36.0 DLL with an unsigned experimental build. Read the installation and recovery instructions before installing. Text found in DLL and ASI files can suggest bindings. Some actions remain unknown or read-only.

## Standalone editor

[Download the standalone editor for Windows x64](https://github.com/Rafa-Arkano/The-One-GTA6/releases/tag/v0.4.0) to edit keyboard, mouse and controller settings with the game closed.

**Preview 0.4.0 · Use the language dropdown in the header.** Detection is based on configuration fields. It works with previously unseen mods that follow supported conventions. Coverage is partial. It cannot change hardcoded inputs in DLL, ASI or script code, binary settings, or bindings managed only in memory. This is a standalone editor. It does not inject anything into the game.

## Quick start

1. Close the game and any launcher that writes configuration files. Unzip the release and run TheOne.exe on Windows x64 with .NET Framework 4.8. The executable is unsigned.
2. Select **Elegir carpeta** and choose the game or mods folder. Prefer a specific mods folder for large installations. **Actualizar** rescans after installing mods.
3. Search by mod, action or value. Filter by **Teclado y ratón** or **Mando**. Double-click a row. Check the file path and use the exact syntax documented by the mod. Suggestions are examples. **Coincide con** indicates an identical value on the same inferred device, not necessarily a conflict.
4. Click **Guardar** to apply that one edit. Check it in game. A launcher may overwrite settings or disable controller input.
5. Missing action? **Abrir archivo** opens one trusted configuration directly. This manual mode also shows unrelated scalar settings. Verify the field before editing. Avoid opening files with secrets or sharing unsanitized screenshots.

**Restore** with the game closed. Find the adjacent original file named like settings.ini.TIMESTAMP.bak, keep a copy of the current file, then copy the chosen backup over settings.ini. Each save backs up the complete file, including any private settings. Keep backups private.

## Compatibility

| Format | Editable subset |
| --- | --- |
| INI / CFG | Single-line name=value entries, including named sections |
| TOML | Simple quoted strings and unsigned decimal integers on separate lines |
| JSON | Nested objects and arrays with simple string or unsigned integer values |

UTF-8 files up to 2 MiB. Automatic scanning looks for names such as hotkey, toggle_key, menu_pad and sections such as Keys, Controls and Gamepad. It skips common caches, assets, translations and backup folders. Use manual mode for unusual names. File links, multiline TOML, escaped JSON string values and other complex formats are outside this preview. Device labels and detection are heuristic. Review each edit. The editor cannot validate every mod's input vocabulary.

Tests cover synthetic mods in all four formats, manual selection, exact backups, stale-file protection and malformed JSON. A read-only installation check identified 149 fields across VODKA, VISF, Kerosene, ViceMenu and OStimGTA. No in-game compatibility certification.

## Para usuarios de habla hispana

Con el juego cerrado, pulsa **Elegir carpeta** y selecciona la instalación o la carpeta de mods. Busca una acción, haz doble clic, escribe el valor según la documentación del mod y pulsa **Guardar**. Si falta una acción, usa **Abrir archivo** para ver campos manualmente. Pueden aparecer ajustes que no son controles. Cada cambio crea una copia .bak junto al original. Para deshacerlo, cierra el juego y copia el contenido de la copia elegida sobre el archivo original. Los controles fijos en el código no se pueden editar.

## Mod authors and contributors

For automatic discovery, expose bindings in a UTF-8 config, for example:

~~~ini
[Keyboard]
OpenMenu=F7
[Gamepad]
OpenMenu=LB+Y
~~~

For unsupported formats, open an issue with the mod name, version, public link, a minimal invented configuration sample and the expected device/action. Never upload game files, personal paths, credentials or full configs.

Build and test from a Windows PowerShell prompt with .\build.ps1. The build uses the installed .NET Framework C# compiler. No external packages or game files are required.

Unofficial community project. No affiliation with Rockstar Games or Take-Two. Original code and documentation © 2026 Rafa-Arkano · [MIT license](LICENSE) · [Third-party notices and suggested credit](DISTRIBUTION.md).
