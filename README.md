# PlankNotify

Plasma Bigscreen has nothing that shows notifications, so what other programs send ("Download finished", "Updates installed", a message from your phone through KDE Connect) is never seen. PlankNotify shows them as small cards in a corner of the TV, over whatever is playing, for a few seconds. They never take the remote, so a film keeps going.

Not made by KDE.

## How it works

- A small part runs in the background in Plasma Bigscreen. It provides the notification service every program on Linux sends to (the freedesktop.org Desktop Notifications Specification), which Plasma's desktop provides itself and Plasma Bigscreen doesn't. In the desktop session it doesn't start.
- Each notification shows as a card with the program's icon or the picture sent with it, its title and its text, and a bar that shrinks as its time runs out. Up to three show at once, the newest nearest the corner; an urgent one has a red border.
- The cards are in a layer above everything, the kind Plasma's own panels use, so they show over full-screen video and never take the remote.
- Buttons in notifications (such as "Open" or "Reply") aren't offered, as the remote can't reach the cards.

Anything can send one, for example from a terminal (the `notify-send` command is in the `libnotify-tools` package):

```
notify-send "Hello" "This shows on the TV"
```

## Settings

Open **PlankNotify** from the launcher.

| Setting | |
|---|---|
| Show notifications | When off, notifications are taken and dropped, so programs sending them don't wait |
| Corner | Where they show; top right by default |
| Size | Small, medium or large |
| Stays up for | As long as each needs (6 to 20 seconds, by its length, or what the program asks for, up to 30), or always 5, 10 or 20 seconds |
| Send a test notification | Shows how they look, the way any program's would |

The choices are kept in `~/.config/planknotifyrc`.

## Installing on openSUSE

```
sudo zypper ar -f https://download.opensuse.org/repositories/home:nhaas1234:PlankStream/openSUSE_Tumbleweed/ plank-stream
sudo zypper ref
sudo zypper in plasma6-bigscreen planknotify
```

On Slowroll, use `openSUSE_Slowroll` in the address instead. It starts by itself at the next sign-in to Plasma Bigscreen; opening **PlankNotify** from the launcher starts it at once.

### On Kalpa

Kalpa's system is read-only, so packages go in with `transactional-update` and take effect after a restart. Plasma Bigscreen isn't there at first, so it goes in too:

```
sudo zypper ar -f https://download.opensuse.org/repositories/home:nhaas1234:PlankStream/openSUSE_Tumbleweed/ plank-stream
sudo transactional-update --continue pkg install plasma6-bigscreen planknotify
sudo reboot
```

`--continue` builds on the newest snapshot, so an update Kalpa has installed but not yet started isn't lost. It starts by itself when you sign in to Plasma Bigscreen.

## Building

Needs Qt 6, KDE Frameworks 6 (CoreAddons, I18n, Kirigami), [LayerShellQt](https://invent.kde.org/plasma/layer-shell-qt) and [bigscreen-ui](https://invent.kde.org/libraries/bigscreen-ui).

```
cmake -B build -DCMAKE_INSTALL_PREFIX=/usr
cmake --build build
sudo cmake --install build
```

## Languages

PlankNotify is in English. In the settings, **Language** chooses the language, or follows the system's. It changes after a restart, which the setting offers.

### Adding a language

No building needed:

1. Copy the template, [`po/planknotify.pot`](po/planknotify.pot), and name it for the language: `de.po`, `es.po`, `pt_BR.po` and so on. A translation tool such as Lokalize or Poedit can start one from the template too.
2. Translate what you like. Lines left empty show in English.
3. Put the file in `~/.local/share/planknotify/translations/` (for everyone on the computer: `/usr/share/planknotify/translations/`).
4. Restart PlankNotify. The language is in the list; choose it.

PlankNotify compiles the file itself at start-up, so gettext's tools aren't needed. Compiled `.mo` files work as well.

To share a translation, send the `.po` file or open a pull request adding it as `po/LANG/planknotify.po`. When the text changes, `po/update.sh` refreshes the template and every translation from the source.

The cards pick up a new language at the next sign-in, as they run in the background.

## Licence

GPL-2.0-or-later. The metadata and icon are CC0-1.0.
