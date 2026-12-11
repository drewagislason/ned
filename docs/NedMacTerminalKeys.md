# Ned on macOS Terminal: adding the modified-arrow keys

Version 1.1.0

macOS Terminal sends nothing useful for keys like `Ctrl-Up`, `Alt-Shift-Left` or `Ctrl-PgDn`.
Ned reads the standard xterm sequences for them (`ESC [ 1 ; <m> A`, etc.), so Terminal's profile
needs a key binding for each one. Typing them into Terminal/Settings/Profiles/Keyboard by hand
takes a long time. `scripts/macos-add-keys.sh` does it for you from the table
`scripts/macos-add-keys.tsv`, and it only **adds** keys. Everything already in the profile stays.

## Usage

Run it from the `ned/scripts` folder:

```
$ cd ned/scripts
$ ./macos-add-keys.sh --help              # help
$ ./macos-add-keys.sh                     # add macos-add-keys.tsv to the current Terminal profile
$ ./macos-add-keys.sh -p Grass            # add them to profile "Grass"
$ ./macos-add-keys.sh -f mykeys.tsv       # use another key table
```

Option | Meaning
------ | -------
`--help`, `-h` | show the help screen
`-p Profile` | Terminal profile, e.g. `Basic`, `Grass`, `"Man Page"` (spaces are fine). Default: the profile of the Terminal tab you run it from. If that can't be found, Terminal's "Default Window Settings"; the script says which it used and why
`-f keys.tsv` | key table to use instead of `macos-add-keys.tsv` in the same folder as the script

The default table is found next to the script, so the script also works when started from
another folder.

## When the keys are applied

If Terminal is running, which is the normal case when you run the script inside Terminal, the
script checks the profile and the table right away and reports any errors. Then it starts a
background helper and says:

```
Quit Terminal (Cmd-Q) to apply; keys take effect when you reopen it.
```

The helper applies the keys right after Terminal quits, then posts a notification. Terminal can
overwrite its settings when it quits, which is why the change waits until then. The helper logs
to `~/Library/Logs/macos-add-keys.log` and gives up after 30 minutes. If Terminal isn't running,
for example when the script is run over ssh, the keys are applied immediately.

## What it does to each key in the table

* Not bound in the profile: **added**.
* Already bound to the same text: counted as **already present**.
* Already bound to something different: **left alone**, and you get a warning with the key, the
  existing value and the table's value. Example: `Alt-Left` is bound to `\033b` on a stock profile
  (word left in the shell), so it is never overwritten.

The summary line reads `Summary: added N, already present N, skipped-conflict N`. When Terminal
is running, the plan is printed as `Plan: would add N, ...` instead, and the helper logs the real
summary after it applies.

Before it changes anything, the script writes a timestamped backup of the Terminal preferences,
`~/Library/Preferences/com.apple.Terminal.plist.ned-backup-YYYYmmdd-HHMMSS`, and prints the
command that restores it (`defaults import com.apple.Terminal '<backup>'`, with Terminal quit).
After the change it re-reads the live preferences and checks that every new key has exactly the
expected value and that nothing else changed.

Keys already in the profile, such as `Option-F1` or the `Shift-Home` scroll actions, are never
rewritten or deleted. The script only adds entries to the profile's `keyMapBoundKeys` dictionary.

## Which profile is the current one?

Without `-p`, the script asks Terminal.app which tab has the same `tty` as the script itself, and
uses that tab's profile. It only does this when it runs inside Terminal.app (`TERM_PROGRAM` is
`Apple_Terminal`). If it can't find out, it uses Terminal's "Default Window Settings" and says why:

* not running inside Terminal.app (for example iTerm2, or over `ssh`);
* no Terminal tab has this script's tty (for example stdin is redirected);
* `osascript` failed. Its error message is shown. If macOS refused to let the script control
  Terminal (error -1743), allow it in System Settings > Privacy & Security > Automation, or pass
  `-p Profile`.

## Profile with no saved keyboard settings

Until you edit a profile's keyboard settings, Terminal keeps no `keyMapBoundKeys` for it and uses
built-in defaults. The script does not create it, because Terminal might then stop using those
defaults. It prints:

```
macos-add-keys.sh: profile 'Grass' has no saved keyboard settings yet, so nothing was changed.
In Terminal > Settings > Profiles > Grass > Keyboard, click "+" then "-",
then run this script again.
```

## The key table

`scripts/macos-add-keys.tsv` is tab separated, one binding per line, `#` starts a comment:

```
key_name <TAB> terminal_key_code <TAB> sequence <TAB> comment
Ctrl-Up        ^F700        \033[1;5A      xterm modifier 5 (Control)
```

* `terminal_key_code` is how Terminal names the key: modifiers (`~` Option, `^` Control,
  `$` Shift) followed by the NSFunctionKey code in hex. Up F700, Down F701, Left F702, Right F703,
  Home F729, End F72B, PageUp F72C, PageDown F72D. `Ctrl-Shift-Up` is `^$F700`.
  Modifiers are written in the order `~ ^ $`. When the script compares keys it ignores the
  order and the case of the hex digits.
* `sequence` is what Terminal sends. `\033` becomes the ESC character.
* The xterm modifier number `m` is 1 + Shift(1) + Alt(2) + Ctrl(4): 2 Shift, 3 Alt, 4 Shift+Alt,
  5 Ctrl, 6 Shift+Ctrl, 7 Alt+Ctrl, 8 Shift+Alt+Ctrl. Arrows, Home and End use `ESC [ 1 ; m X`
  (X = A Up, B Down, C Right, D Left, H Home, F End). PageUp and PageDown use `ESC [ 5 ; m ~`
  and `ESC [ 6 ; m ~`.
* If `key_name` is a recognisable name (`Ctrl-Shift-Left`), the script checks that it agrees with
  `terminal_key_code` and stops on a typo.

Notes on the shipped table:

* `Alt-Left` and `Alt-Right` are `\033b` and `\033f`, Terminal's own defaults. FlyKey decodes
  them as Alt-Left and Alt-Right, so there is nothing to change.
* `Alt-Up` and `Alt-Down` are the xterm sequences `\033[1;3A` and `\033[1;3B`, as FlyKey expects.
  Section 1.4 of NedManual.md still says to set `Alt-Up` to `\033[5~` (PgUp) and `Alt-Down` to
  `\033[6~`. That is the older advice, from before FlyKey. If you set those two by hand
  earlier, the script reports them as conflicts and leaves them alone.
* Plain arrows are not in the table (Terminal already sends `ESC [ A`..`D`). Plain Home, End,
  PageUp, PageDown and the `Shift-` versions of those four keys are scroll actions in Terminal's
  default key list, so their rows are commented out at the bottom of the file. Uncomment them to
  override on purpose.
* On a laptop, Home, End, PageUp and PageDown are `Fn-Left`, `Fn-Right`, `Fn-Up`, `Fn-Down`.

## Things that can still get in the way

* **System shortcuts.** macOS can grab `Ctrl-Arrow` (Mission Control, switching Spaces) before
  Terminal sees it. If `Ctrl-Left` switches desktops, turn those off in System Settings >
  Keyboard > Keyboard Shortcuts > Mission Control.

## Checking the result

Profile names are listed in Terminal > Settings > Profiles.

```
$ defaults export com.apple.Terminal /tmp/t.plist
$ /usr/libexec/PlistBuddy -c "Print :'Window Settings':Basic:keyMapBoundKeys" /tmp/t.plist | cat -v
```

`cat -v` shows the ESC character as `^[`. Then open a new Terminal window and run `cat -v`, press
`Ctrl-Up`, and you should see `^[[1;5A`. Press `Ctrl-C` to leave `cat`.

## Suggested replacement for the last paragraph of NedManual.md section 1.4

> In macOS, Terminal does not send most modified arrow keys by default. Run
> `scripts/macos-add-keys.sh` (see `docs/NedMacTerminalKeys.md`) to add `Ctrl-`, `Alt-`, `Shift-` and
> combined versions of the arrow, Home, End, PgUp and PgDn keys to a Terminal profile without
> disturbing the keys already in it. Or add them by hand in Terminal/Settings/Profiles/Keyboard,
> for example `Ctrl-Up` as `\033[1;5A` and `Ctrl-Down` as `\033[1;5B`.

## Version history

* 1.1.0: simpler interface (`--help`, `-p`, `-f`); moved to `scripts/`; when Terminal is running
  the keys are always applied after Terminal quits, without a flag.
* 1.0.1: `--help` works; `-l` removed; no more crash on profile names or values with non-ASCII or
  invalid bytes; the default profile is the one of the Terminal tab you run the script from.
* 1.0.0: first version.
