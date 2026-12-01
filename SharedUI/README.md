# SharedUI: the Findex look for every app in the suite

This folder is the suite's shared Qt Quick UI library. Its visual language is
taken from **Findex** (theme tokens, foundation components and the monochrome
icon set). Every desktop app compiles `SharedUI.qrc` into its executable and
imports the QML from `qrc:/SharedUI/...`. Nothing is installed or loaded at
run time from disk.

## Layout

| Folder | What it is | Import |
| --- | --- | --- |
| `theme/` | Findex `AppTheme` (light/dark colours), `Metrics` (radius, spacing, sizes) and `Typography` singletons, copied from Findex unchanged. | `import "qrc:/SharedUI/theme" as Theme` |
| `foundation/` | Findex foundation components (`AppIcon`, `IconButton`, `StyledMenu`, `StyledMenuItem`, `StyledMenuSeparator`, `WindowButton`, `ThinProgressBar`, `NotificationCard`, `BaseTooltip`, `InlineRenameField`, `SelectionBand`, `ExplorerScrollbarH/V`). Only the icon path was changed. | `import "qrc:/SharedUI/foundation" as Fx` |
| `components/` | The Findex `F*` component set first built for Arky (`FButton`, `FIcon`, `FMenu`, `FComboBox`, `FDialog`, `FWindowButton`, ...). They keep their Findex-style APIs (`label`, `onTriggered`, `iconName`). | `import "qrc:/SharedUI/components" as Ui` |
| `controls/` | **Drop-in Qt Quick Controls** in the Findex style: `Button`, `ToolButton`, `TextField`, `TextArea`, `CheckBox`, `ComboBox`, `SpinBox`, `Slider`, `TabBar`, `TabButton`, `Dialog`, `DialogButtonBox`, `Menu`, `MenuItem`, `MenuSeparator`, `ScrollBar`, `ScrollView`, `ProgressBar`, `BusyIndicator`, `GroupBox`, `Pane`, `Frame`, `ToolBar`, `ToolTip`, `ItemDelegate`, `Label`. Each keeps the same properties and signals as the Qt control it replaces. | `import "qrc:/SharedUI/controls" as UI` |
| `assets/icons/{light,dark}` | Findex's icon set. `light/` icons are drawn on dark themes and `dark/` icons on light themes. | `qrc:/SharedUI/assets/icons/...` |

## Using it in an app

1. Add the resource file to the app's GUI target (and to any test target that
   loads the app's QML):

   ```lua
   add_files("UI/resources.qrc", "../SharedUI/SharedUI.qrc")
   ```

2. Import it in QML and use the qualified controls:

   ```qml
   import QtQuick
   import QtQuick.Controls
   import "qrc:/SharedUI/theme" as Theme
   import "qrc:/SharedUI/controls" as UI

   ApplicationWindow {
       // Let the app's own light/dark preference drive the Findex theme.
       Binding { target: Theme.AppTheme; property: "mode"; value: dark ? "Dark" : "Light" }
       color: Theme.AppTheme.bg
       palette.windowText: Theme.AppTheme.text

       UI.Button { text: "Save"; highlighted: true; onClicked: save() }
   }
   ```

   Because the drop-in controls keep the Qt API, turning `Button { ... }` into
   `UI.Button { ... }` changes only how the control looks.

3. Packaging: pass `--qmldir "$PWD/../SharedUI"` (Windows) or
   `-qmldir="$PWD/../SharedUI"` (macOS) to the deploy tool next to the app's
   own QML directory, so the Qt QML modules used here are deployed too.

## Style rules (from Findex)

- Use the colours in `Theme.AppTheme`. Don't hard-code new colours. Use
  `accent` for primary actions and the current selection, `hover`/`pressed`
  for interaction, and `border`/`separator` for lines.
- Use the sizes in `Theme.Metrics`: 6 px radius for buttons, 8 px for fields,
  10 px for popups and cards; 24/28/32/40 px control heights.
- Use the sizes in `Theme.Typography`: 11 caption, 12 body, 13 large body,
  14 subtitle, 15 small title.
- A primary button is `highlighted: true`. A borderless one is `flat: true`.

## Adding a control

Put it in `controls/` (Qt-compatible API) or `components/` (Findex-style API).
Then run `python SharedUI/gen-qrc.py` to refresh `SharedUI.qrc`. Inside
`controls/`, always base the control on the qualified Basic type
(`import QtQuick.Controls.Basic as B` then `B.Button { ... }`). An unqualified
`Button {}` inside `controls/Button.qml` would instantiate itself.

Findex is MIT licensed; see `LICENSE-FINDEX.txt`.
