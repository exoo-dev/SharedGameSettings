# Shared Game Settings

**Shared Game Settings** is a game settings framework: each setting is a small object, written in C++ or Blueprint, that knows how to read, write and apply one value. The plugin handles the rest: Apply / Revert, Reset to default, saving the player's choices, change events, and a widget base for your settings menu. It ships ready-made video, display and audio settings.

Version 1.0.0 — supports Unreal Engine 5.8.

---

## Table of Contents

1. [Quick Start](#quick-start)
2. [Core Concepts](#core-concepts)
3. [Setting Reference](#setting-reference)
4. [Writing a Setting](#writing-a-setting)
5. [Built-in Settings](#built-in-settings)
6. [Display Settings](#display-settings)
7. [Registry API](#registry-api)
8. [Setting Widgets](#setting-widgets)
9. [Project Settings Reference](#project-settings-reference)
10. [Where Values Are Saved](#where-values-are-saved)
11. [Troubleshooting](#troubleshooting)

---

## Quick Start

### 1. Author your settings

1. Create a data asset of type **Shared Game Settings - Collection**, e.g. `DA_SettingsCollection_Video`.
2. In its `Settings` array, add entries from the class dropdown: built-in ones such as *Video - VSync*, or your own setting Blueprints.
3. Give each entry a unique **Setting ID**, a **Display Name**, and a **Setting Category** (e.g. the menu tab it belongs to).
4. Enable **Is User Preference** on settings whose value the plugin should save for you.

### 2. Register the collection

List the collection in `Project Settings → Plugins → Shared Game Settings → Setting Collections`. Collections register in array order, which is also their apply order.

### 3. Build a settings row

1. Create a Widget Blueprint whose parent is **Shared Game Setting Widget** and add your control (slider, checkbox, option selector…).
2. Override **On Setting Refreshed**: call `GetSetting`, cast it to its value type (e.g. `Shared Game Setting Value Bool`), and show `GetDisplayValue` and `DisplayName` on your control.
3. When the player changes the control, call `StageValue` (or `StageSelectedIndex` for option lists) on that setting.
4. Place the row in your menu and set its **Setting ID**.

### 4. Apply or revert

For settings with **Requires Apply**, call `ApplyPendingChangesInCategory` / `RevertPendingChangesInCategory` on the registry from your menu's Apply and Back buttons. Other settings apply as soon as they are staged.

```cpp
USharedGameSettingRegistry* Registry = LocalPlayer->GetSubsystem<USharedGameSettingRegistry>();
Registry->ApplyPendingChangesInCategory(TEXT("Video"));
```

---

## Core Concepts

| Piece | Class | Role |
|---|---|---|
| **Setting** | `USharedGameSetting` | Base of every setting: ID, category, display name, description, flags, change events. |
| **Value types** | `USharedGameSettingValueBool` / `Discrete` / `Scalar` / `Color` | Toggle, option list, number and color settings. They own staging, Apply, Revert, Reset, saving and notifying. |
| **Action** | `USharedGameSettingAction` | A setting that runs something instead of holding a value, e.g. Reset to Defaults. |
| **Collection** | `USharedGameSettingCollection` | Data asset holding setting entries, authored inline. |
| **Registry** | `USharedGameSettingRegistry` | Local player subsystem: registers the collections, finds settings, applies and reverts. |
| **Preferences** | `USharedUserPreferencesSubsystem` | Key/value JSON store where user preferences are saved. Usable on its own. |
| **Setting Widget** | `USharedGameSettingWidget` | Base for one settings row, bound by Setting ID. |

**Settings only do target I/O.** A setting subclass reads and writes its target (a CVar, `UGameUserSettings`, a gameplay system…) and nothing else. Staging, saving, events and UI state come from its value type.

**Per player.** The registry is a local player subsystem and copies every collection entry for its player, so split-screen players have independent settings.

**Staged or immediate.** With `Requires Apply`, an edit is staged until the menu applies it, and can be reverted; the UI shows the staged value. Without it, an edit is written, saved and broadcast at once.

**One change event.** Every change broadcasts `OnSettingChanged(Setting, Reason)` on the setting and `OnAnySettingChanged(Setting, Reason)` on the registry. Rows and dependent settings refresh from it.

| Reason | When |
|---|---|
| `Edited` | An edit was staged, waiting for Apply. |
| `Applied` | A value was written to the target (and saved). |
| `Reverted` | A staged edit was discarded. |
| `Reset` | The setting went back to its default. |
| `Loaded` | The saved value was restored at startup. |
| `External` | The target changed outside the settings system, e.g. the engine reverting a video mode. |

---

## Setting Reference

Fields every setting entry has, set in the collection:

| Field | Default | Description |
|---|---|---|
| `Setting ID` | None | Unique identifier, used for lookup and as the save key. Entries without one, or with a duplicate, are skipped with a warning. |
| `Setting Category` | None | Groups settings for `…InCategory` operations, e.g. one menu tab. |
| `Display Name` / `Description` | — | Text for the settings UI. |
| `Requires Apply` | `false` | Edits are staged until applied, and can be reverted. |
| `Requires Confirmation` | `false` | Metadata for the menu, e.g. a "Keep these settings?" countdown after a display change. |
| `Is User Preference` | `false` | The plugin saves the value to the preferences store and restores it at startup. |
| `Preference Key` | None | Save key; falls back to `Setting ID`. |

Value-type fields:

| Type | Fields |
|---|---|
| **Bool** | `Default Value` |
| **Scalar** | `Min Value`, `Max Value`, `Step Size`, `Default Value`. Staged values are clamped to the range. |
| **Discrete** | Options come from `GetOptions`; default from `GetDefaultIndex` (0). |
| **Color** | `Default Value`, `Allow Alpha` (off forces opaque colors), `Palette` (swatches for the UI; empty means free editing). |

---

## Writing a Setting

Subclass a value type in C++ or Blueprint, and override only the target hooks:

| Hook | Override to |
|---|---|
| `GetValue` / `SetValue` | Read / write the target. Discrete: `GetSelectedIndex` / `SetSelectedIndex`, plus `GetOptions`. Do nothing else in `SetValue`: the value type saves and notifies. |
| `GetDefaultValue` (`GetDefaultIndex`) | Return the value Reset goes back to. Optional; uses the `Default Value` field otherwise. |
| `ApplySetting` | Push the current value to its target system, if that is a separate step. Optional. |
| `IsEditable` | Return false with a reason to grey the setting out, e.g. when another setting disables it. Optional. |

From the UI, edit through `StageValue` / `StageSelectedIndex` and read `GetDisplayValue` / `GetDisplayIndex`; never call `SetValue` directly. A backend whose target changed on its own calls `NotifyChanged(External)` so rows refresh.

Blueprint example, a setting that drives a gameplay value:

1. Create a Blueprint whose parent is `Shared Game Setting Value Scalar`, with a `CurrentValue` float variable.
2. Override **Get Value** to return `CurrentValue`. In the **Set Value** event, store the new value, then call `Apply Setting`.
3. In **Apply Setting**, push `CurrentValue` to your system.
4. Add it to a collection with **Is User Preference** on.

For an action, subclass `Shared Game Setting Action`, override **Execute Action**, and call `NotifyExecuted` at the end.

---

## Built-in Settings

Pick these from the collection's class dropdown:

| Name | Drives |
|---|---|
| Video - Display Screen | Monitor, through `UGameUserSettings` |
| Video - Window Mode | Fullscreen, Borderless or Windowed |
| Video - Aspect Ratio | Nothing stored; filters the Resolution options |
| Video - Resolution | `SetScreenResolution` |
| Video - VSync | `SetVSyncEnabled` |
| Video - Frame Rate Limit | `SetFrameRateLimit`; options default to 30/60/120/144/240/Unlimited |
| Video - Scalability Quality | The overall preset or one quality group, picked per entry |
| Video - Resolution Scale | `SetResolutionScaleNormalized` (0–1). Keep `Min Value` above 0. |
| Video - Dynamic Resolution | `SetDynamicResolutionEnabled` |
| Audio - Output Device | The main audio output device; System Default plus active devices. Saves the device itself: leave `Is User Preference` off. |
| Action - Reset to Defaults | Resets every registered setting |

Video settings are saved by the engine in `GameUserSettings.ini`, not in the preferences store.

---

## Display Settings

Display Screen, Window Mode, Aspect Ratio and Resolution only make sense together, and work as one group:

- **Applied together.** Any write captures the monitor, window mode and resolution, then applies them at once. Give all four the same `Requires Apply`.
- **Options follow each other.** Each builds its options from the others' staged values. Picking a monitor or window mode discards a staged aspect ratio or resolution; picking an aspect ratio discards a staged resolution.
- **No exclusive fullscreen.** Fullscreen and Borderless both use windowed fullscreen. Fullscreen renders gameplay at the picked resolution and scales it to the monitor, with aspect-ratio bars where needed, while UI stays sharp at the monitor's resolution. This needs `USharedGameViewportClient` (see below).

| | Fullscreen | Borderless | Windowed |
|---|---|---|---|
| Aspect Ratio | Allowed ratios | Disabled; the monitor's ratio | Disabled; the window's ratio |
| Resolution | The monitor's modes at that ratio | Disabled; the monitor's size | Disabled; the window size |

- A new monitor, Borderless, or switching into Fullscreen picks the monitor's ratio (nearest allowed) and native resolution.
- Sizes belong to the nearest allowed ratio, so 1366×768 counts as 16:9. When a monitor has no size in the picked ratio, the other allowed sizes are listed instead.

**Keep these settings?** After an `Applied` change on a setting with `Requires Confirmation`, show a countdown and call `ConfirmDisplaySettings` or `RevertDisplaySettings` (`Shared Display Settings Library`). The plugin never reverts on its own. Reverting also restores Fullscreen vs. Borderless, which the engine's window mode alone cannot tell apart.

**Viewport client.** Set `Project Settings → Engine → General Settings → Game Viewport Client Class` to `SharedGameViewportClient` for the Fullscreen scaling and the aspect-ratio cap. A custom viewport client gets only the cap, by calling `SharedGameSettingsUtils::ApplyGameplayAspectRatioCap` in its `LayoutPlayers`, after `Super`.

---

## Registry API

`USharedGameSettingRegistry`, a local player subsystem. In Blueprint, get it from the owning local player.

| Function | Description |
|---|---|
| `FindSettingByID(ID)` | The player's setting with this ID, or null. |
| `FindSettingByClass(Class)` | The first setting of this class or a subclass (`FindSetting<T>()` in C++). |
| `GetSettingsInCategory(Category)` | The player's settings in this `Setting Category`, in collection order, e.g. to create one row per setting in a menu tab. |
| `ApplyAllSettings()` | Applies every registered setting, e.g. after a bulk load. |
| `ResetAllSettings()` | Resets every registered setting to its default. |
| `HasPendingChanges()` / `ApplyPendingChanges()` / `RevertPendingChanges()` | Staged edits of every setting. |
| `HasPendingChangesInCategory(Category)` / `ApplyPendingChangesInCategory` / `RevertPendingChangesInCategory` | The same, for one `Setting Category`. |

| Event | Fires when |
|---|---|
| `OnAnySettingChanged(Setting, Reason)` | Any registered setting changed, with its reason. |

On each setting: `ResetToDefault`, `HasPendingChange`, `IsEditable`, `ApplySetting`, `GetOwningPlayer`, and the `OnSettingChanged` event.

**Preferences store** (`USharedUserPreferencesSubsystem`), for values that are not settings: `HasKey`, `GetNumber` / `SetNumber`, `GetBool` / `SetBool`, `GetString` / `SetString`, `RemoveKey`. Writes are saved according to `Preferences Flush Mode`.

---

## Setting Widgets

`USharedGameSettingWidget` binds one setting to a Blueprint-owned row. It works with any control and needs no other plugin.

| Member | Description |
|---|---|
| `Setting ID` | The setting this row shows, resolved for the widget's owning local player. `SetSettingID` rebinds it; None clears it. |
| `Disabled Behavior` | When the setting is missing or not editable: **Disable** (default) keeps it visible but disabled; **Disable And Collapse Control** also collapses an optional child named `SettingControl`; **Collapse** hides the whole row. |
| `Disabled Reason` | The setting's `IsEditable` reason, updated before each refresh. |
| `On Setting Refreshed` | Blueprint event: read the setting and update your control here, with silent setters. |
| `GetSetting` | The bound setting, or null if the ID is not registered. |
| `IsSettingEditable`, `HasPendingChange`, `ResetSetting` | Helpers for the row's own buttons. |

The row refreshes whenever any registered setting changes, so rows that depend on another setting update too. Refreshes are batched to once per frame, so dragging a slider stays smooth. Create rows with an owning player, and handle a null `GetSetting`.

> Do not stage edits inside `On Setting Refreshed`: an edit notifies the registry again, which refreshes the rows again.

---

## Project Settings Reference

`Project Settings → Plugins → Shared Game Settings` (class `USharedGameSettingsDeveloperSettings`, saved to `DefaultGame.ini`).

### Shared Game Settings

| Setting | Default | Description |
|---|---|---|
| `Setting Collections` | empty | Collections to register, in apply order. Only listed collections are registered. |

### Display

| Setting | Default | Description |
|---|---|---|
| `Allowed Aspect Ratios` | 16:9, 16:10, 4:3, 21:9 | Ratios offered by Aspect Ratio, in this order. Resolution lists only sizes matching them. |
| `Limit Gameplay Aspect Ratio` | `false` | Caps every player's view at the widest allowed ratio, with bars on wider screens, and hides wider resolutions. Needs the viewport client. |

### User Preferences

| Setting | Default | Description |
|---|---|---|
| `Preferences Flush Mode` | Deferred | **Deferred** groups writes into one save; **Immediate** saves on every change. |
| `Preferences Storage Location` | User Settings Directory | See [Where Values Are Saved](#where-values-are-saved). |
| `Preferences Relative File Path` | `UserPreferences.json` | File path under the base directory. |
| `Preferences Save Slot Name` | `UserPreferences` | Slot name with the Platform Save System. |

---

## Where Values Are Saved

| Setting | Storage |
|---|---|
| `Is User Preference` on | The preferences store, under `Preference Key` (or `Setting ID`) |
| Built-in video settings | The engine's `GameUserSettings.ini` |
| Anything else | Wherever its `SetValue` writes |

| `Preferences Storage Location` | Where |
|---|---|
| **User Settings Directory** (default) | `%LOCALAPPDATA%/<Project>/UserPreferences.json` on Windows. Per user, always writable. |
| **Project Saved Directory** | `<Project>/Saved/`, or `%LOCALAPPDATA%/<Project>/Saved/` in Shipping desktop builds. |
| **Platform Save System** | The platform's save system, per signed-in user. Use on consoles. |

Pick per platform by overriding `PreferencesStorageLocation` in `Config/<Platform>/<Platform>Game.ini`.

- Discrete settings save the option **index**: reordering a setting's options changes what saved values point to.
- Color settings save `#RRGGBBAA`.

---

## Troubleshooting

All warnings are logged to **`LogSharedGameSettings`**: skipped collection entries, and preferences that fail to load or save.

**A row shows nothing, or `GetSetting` is null.**
The Setting ID does not match an entry, the collection is not listed in `Setting Collections`, or the widget was created without an owning player.

**An entry is ignored.**
It has no Setting ID, or its ID is already used by an earlier entry. Check the log.

**A saved setting has no effect after a restart.**
Saved values are restored when the local player is created, before any player controller or pawn exists. A setting whose `ApplySetting` needs them must be applied again later, e.g. `FindSettingByID` then `ApplySetting` in your PlayerController's BeginPlay.

**Apply does nothing.**
The setting does not have `Requires Apply` (it was already applied when staged), or its `Setting Category` does not match the category you apply.

**Options of a saved Discrete setting are wrong after an update.**
Its options were reordered; the saved index now points to another option.

**Fullscreen resolution or aspect-ratio bars have no effect.**
The Game Viewport Client Class is not `SharedGameViewportClient`. In the editor, the normal viewport is kept; test in a packaged build or with `-game`.
