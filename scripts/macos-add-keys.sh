#!/bin/bash
#
# macos-add-keys.sh - add xterm-style modifier-key bindings to a macOS Terminal.app profile
#
# Terminal.app (Settings > Profiles > Keyboard) sends nothing useful for keys like Ctrl-Up,
# Shift-Alt-Left or Ctrl-PgDn. This script adds the "key -> escape sequence" bindings in
# macos-add-keys.tsv (next to this script) to one Terminal profile WITHOUT disturbing the
# bindings the profile already has: it only ever ADDS keys the profile doesn't bind yet.
#
#   ./macos-add-keys.sh                  current profile, default table
#   ./macos-add-keys.sh -p Grass         profile Grass
#   ./macos-add-keys.sh -f keys.tsv      another table
#   ./macos-add-keys.sh --help
#
# If Terminal.app is running, the keys are applied by a background helper right after Terminal
# quits, because Terminal can overwrite its settings when it quits. If Terminal isn't running
# (e.g. over ssh), they are applied immediately.
#
# Written to run on a stock Mac: /bin/bash 3.2, /usr/libexec/PlistBuddy, plutil, defaults,
# osascript. No python3, jq or Homebrew. See docs/NedMacTerminalKeys.md for the details.
#
# Exit status: 0 ok (applied, scheduled, nothing to do, or conflicts reported and left alone)
#              1 usage or other error     2 profile not found / can't tell which profile
#              3 profile has no saved keyMapBoundKeys yet
#              5 a safety check failed (nothing was imported, or the result is reported bad)
#
set -eu

# Work in bytes. macOS awk/sed/tr are multibyte aware and fail ("towc: multibyte conversion
# failure", "illegal byte sequence") on text that isn't valid in the current UTF-8 locale, and
# Terminal preferences can hold profile names or values with any bytes. Nothing here needs
# character semantics, so use the C locale everywhere. Exported, so the helper gets it too.
export LC_ALL=C

VERSION=1.1.0
PROG=${0##*/}
SCRIPT_DIR=$(dirname "$0")
case $SCRIPT_DIR in
  /*) ;;
  *)  SCRIPT_DIR=$PWD/$SCRIPT_DIR ;;
esac
SELF=$SCRIPT_DIR/$PROG

DOMAIN=com.apple.Terminal
PB=${PLISTBUDDY:-/usr/libexec/PlistBuddy}
ESC=$'\033'
WAIT_SECS=1800            # how long the helper waits for Terminal.app to quit (30 minutes)

PROFILE=
PROFILE_SRC=
HELPER=0
TSV=
work=

n_add=0
n_present=0
n_conflict=0
GOT=

usage() {
  cat <<EOF

$PROG $VERSION - add full set of cursor keys to a macOS Terminal profile

Usage: ./$PROG                     add macos-add-keys.tsv to the current Terminal profile
       ./$PROG -p Profile          add them to the profile named Profile (e.g. Grass)
       ./$PROG -f keys.tsv         use this key table instead of macos-add-keys.tsv
       ./$PROG --help              this help (-h works too)

Before running the script for the first time on a profile, go into
Terminal/Settings/Profiles/Keyboard and press on the + to add a key/actiopn (doesn't matter what),
then - to delete the added key/action. This forces that profile to write its list of keys, so this
script can modify it.

Keys are only added: a key the profile already binds is kept as it is. If it is bound to
something different from the table, it is left alone and reported as a conflict.
The current profile is the profile of the Terminal tab you run the script from.

The script waits in the background and applies the keys after you quit Terminal with Cmd-Q, because
Terminal can overwrite its settings when it quits. The keys take effect when you reopen Terminal.
The helper logs to ~/Library/Logs/macos-add-keys.log and gives up after 30 minutes. If Terminal
isn't running (e.g. over ssh), it applies right away.

EOF
}

die() {   # die STATUS MESSAGE...
  local st=$1
  shift
  printf '%s: %s\n' "$PROG" "$*" >&2
  exit "$st"
}
warn() { printf '%s: WARNING: %s\n' "$PROG" "$*" >&2; }

cleanup() {
  if [ -n "$work" ] && [ -d "$work" ]; then
    rm -rf "$work"
  fi
}

# Print $1 with ESC characters shown as \033 so values are readable on screen.
show() { printf '%s' "$1" | LC_ALL=C sed "s/$ESC/\\\\033/g"; }

terminal_running() { pgrep -x Terminal >/dev/null 2>&1; }

# PlistBuddy entry path to a profile's keyMapBoundKeys dictionary. Single quotes keep spaces
# in "Window Settings" and in profile names together.
kb_path() { printf ":'Window Settings':'%s':keyMapBoundKeys" "$1"; }

# canon_key KEY -> prints the canonical spelling of a Terminal key name: modifier prefixes in
# a fixed order (~ Option, ^ Control, $ Shift, with @ Command and # keypad first) + the hex code
# in upper case. Returns 1 if KEY doesn't look like "<modifiers><4 hex digits>". Used to compare
# keys no matter what order Terminal (or a hand edit) wrote the modifiers in.
canon_key() {
  local k=$1 re='^([~^$@#]*)([0-9A-Fa-f]{4})$' pre hex m='' c
  [[ $k =~ $re ]] || return 1
  pre=${BASH_REMATCH[1]}
  hex=$(printf '%s' "${BASH_REMATCH[2]}" | tr 'a-f' 'A-F')
  for c in '@' '#' '~' '^' '$'; do
    case $pre in
      *"$c"*) m=$m$c ;;
    esac
  done
  printf '%s%s' "$m" "$hex"
}

# ------------------------------------------------------------------------------------------
# Key table
# ------------------------------------------------------------------------------------------

# Expected terminal_key_code for the key part of key_name (the last "-" separated word).
base_code() {
  case $1 in
    Up) echo F700 ;;     Down) echo F701 ;;    Left) echo F702 ;;   Right) echo F703 ;;
    Home) echo F729 ;;   End) echo F72B ;;      PgUp|PageUp) echo F72C ;;
    PgDn|PageDown) echo F72D ;;
    *) echo '' ;;
  esac
}

# check_name KEYNAME CANON -> error text if a recognisable KEYNAME (Ctrl-Shift-Left, ...)
# disagrees with the terminal_key_code CANON; prints nothing if it agrees or is free-form.
check_name() {
  local name=$1 canon=$2 w rest mods='' base='' code want
  rest=$name
  while [ -n "$rest" ]; do
    w=${rest%%-*}
    if [ "$w" = "$rest" ]; then rest=''; else rest=${rest#*-}; fi
    case $w in
      Ctrl|Control) mods=$mods^ ;;
      Alt|Option)   mods=$mods~ ;;
      Shift)        mods=$mods'$' ;;
      *)            base=$w ;;
    esac
  done
  code=$(base_code "$base")
  [ -n "$code" ] || return 0
  want=$(canon_key "$mods$code") || return 0
  if [ "$want" != "$canon" ]; then
    printf 'name "%s" implies key %s but terminal_key_code is %s' "$name" "$want" "$canon"
  fi
}

# parse_table TSV OUT -> OUT gets "canonical-key<TAB>name<TAB>value" lines (value has real ESC).
parse_table() {
  local tsv=$1 out=$2 line trimmed n=0 name code seq rest canon val msg dupval dc dv dupsame
  : > "$out"
  [ -r "$tsv" ] || die 1 "can't read key table: $tsv"
  while IFS= read -r line || [ -n "$line" ]; do
    n=$((n + 1))
    line=${line%$'\r'}
    trimmed=${line#"${line%%[![:space:]]*}"}
    case $trimmed in
      ''|'#'*) continue ;;
    esac
    name='' code='' seq='' rest=''
    IFS=$'\t' read -r name code seq rest <<< "$line"
    if [ -z "$name" ] || [ -z "$code" ] || [ -z "$seq" ]; then
      die 1 "$tsv:$n: need 3 tab-separated columns: key_name, terminal_key_code, sequence"
    fi
    canon=$(canon_key "$code") || die 1 "$tsv:$n: bad terminal_key_code '$code' (want e.g. ^F700, ~\$F702)"
    case $canon in
      *@*|*'#'*) die 1 "$tsv:$n: Command (@) and keypad (#) modifiers are not supported: $code" ;;
    esac
    msg=$(check_name "$name" "$canon")
    [ -z "$msg" ] || die 1 "$tsv:$n: $msg"
    val=${seq//\\033/$ESC}
    case $val in
      *\\*)        die 1 "$tsv:$n: sequence '$seq': only the escape \\033 is supported" ;;
      *[\'\"[:space:]]*) die 1 "$tsv:$n: sequence '$seq': quotes and spaces are not supported" ;;
    esac
    dupval='' dupsame=0
    while IFS=$'\t' read -r dc _ dv; do
      if [ "$dc" = "$canon" ]; then
        dupval=x
        [ "$dv" != "$val" ] || dupsame=1
      fi
    done < "$out"
    if [ -n "$dupval" ]; then
      # same key listed twice: fine if it carries the same text, an error otherwise
      if [ "$dupsame" != 1 ]; then
        die 1 "$tsv:$n: key $canon is listed twice with different sequences"
      fi
      continue
    fi
    printf '%s\t%s\t%s\n' "$canon" "$name" "$val" >> "$out"
  done < "$tsv"
  [ -s "$out" ] || die 1 "no keys found in $tsv"
}

# ------------------------------------------------------------------------------------------
# Preferences access (all through cfprefsd via defaults export / import)
# ------------------------------------------------------------------------------------------

# snapshot FILE: export the whole com.apple.Terminal domain as a binary plist.
snapshot() {
  rm -f "$1"
  defaults export "$DOMAIN" "$1" || die 1 "'defaults export $DOMAIN' failed"
  [ -s "$1" ] || die 1 "'defaults export $DOMAIN' wrote nothing - has Terminal ever been run?"
  plutil -convert binary1 "$1" || die 1 "plutil could not read the exported preferences"
}

profile_exists() { "$PB" -c "Print :'Window Settings':'$2'" "$1" >/dev/null 2>&1; }

have_keymap() { "$PB" -c "Print $(kb_path "$2")" "$1" >/dev/null 2>&1; }

# get_value FILE PROFILE KEY -> sets GOT to the raw string (trailing newline kept exactly).
get_value() {
  local out
  out=$("$PB" -c "Print $(kb_path "$2"):'$3'" "$1" 2>/dev/null && printf x) || return 1
  out=${out%x}
  GOT=${out%$'\n'}
}

# build_map DUMPFILE MAPFILE: DUMPFILE is PlistBuddy's "Print" of keyMapBoundKeys; MAPFILE gets
# "canonical-key<TAB>key-as-stored" for each top-level entry.
build_map() {
  local k c line rest
  : > "$2"
  while IFS= read -r line || [ -n "$line" ]; do
    # top-level entries are indented by exactly 4 spaces; nested content is indented more
    case $line in
      '    '[!\ ]*) ;;
      *) continue ;;
    esac
    rest=${line#    }
    case $rest in
      *' = '*) k=${rest%% = *} ;;
      *) continue ;;
    esac
    c=$(canon_key "$k") || continue
    printf '%s\t%s\n' "$c" "$k" >> "$2"
  done < "$1"
}

# ------------------------------------------------------------------------------------------
# Which profile?
# ------------------------------------------------------------------------------------------

# profile_of_my_tab: prints the profile of the Terminal tab whose tty is this script's tty.
# Sets OSA_ERR to osascript's stderr if osascript failed. Returns 1 if there is no answer.
OSA_ERR=
profile_of_my_tab() {
  local mytty out rc
  OSA_ERR=
  mytty=$(tty 2>/dev/null) || return 1          # "not a tty" when stdin isn't a terminal
  case $mytty in
    /dev/*) ;;
    *) return 1 ;;
  esac
  out=$(osascript - "$mytty" 2> "$work/osa.err" <<'APPLESCRIPT'
on run argv
  set myTty to item 1 of argv
  tell application "Terminal"
    repeat with w in windows
      repeat with t in tabs of w
        try
          if (tty of t) is myTty then return (name of current settings of t)
        end try
      end repeat
    end repeat
  end tell
  return ""
end run
APPLESCRIPT
  )
  rc=$?
  OSA_ERR=$(cat "$work/osa.err" 2>/dev/null) || OSA_ERR=
  [ "$rc" -eq 0 ] || return 1
  [ -n "$out" ] || return 1
  printf '%s' "$out"
}

detect_profile() {
  local p='' why=''
  if [ "${TERM_PROGRAM:-}" != Apple_Terminal ]; then
    why="not running inside Terminal.app"
  elif ! terminal_running; then
    why="Terminal.app is not running"
  elif profile_of_my_tab > "$work/tabprofile.txt"; then
    # not in $(...), so OSA_ERR set by the function survives
    PROFILE=$(cat "$work/tabprofile.txt")
    PROFILE_SRC="Terminal tab you ran it from"
    return 0
  elif [ -n "$OSA_ERR" ]; then
    warn "couldn't ask Terminal.app which profile this tab uses; osascript said:"
    printf '    %s\n' "$OSA_ERR" >&2
    case $OSA_ERR in
      *-1743*|*"Not authorized"*)
        warn "macOS is refusing automation of Terminal. Allow it in System Settings > Privacy & Security > Automation (Terminal controlling Terminal), or pass the profile with -p." ;;
    esac
    why="osascript failed"
  else
    why="no Terminal tab has this script's tty"
  fi
  p=$(defaults read "$DOMAIN" "Default Window Settings" 2>/dev/null) || p=
  [ -n "$p" ] || die 2 "can't tell which profile to use ($why); pass one with -p"
  PROFILE=$p
  PROFILE_SRC="Terminal's \"Default Window Settings\", because $why"
}

# ------------------------------------------------------------------------------------------
# Plan: compare the table against what the profile already binds
# ------------------------------------------------------------------------------------------

# classify: sets n_add / n_present / n_conflict and writes $work/add.txt ("key<TAB>value").
classify() {
  local orig=$work/orig.plist canon name val existing cur mc mk
  : > "$work/add.txt"
  : > "$work/map.txt"
  n_add=0 n_present=0 n_conflict=0
  first=''
  if have_keymap "$orig" "$PROFILE"; then
    "$PB" -c "Print $(kb_path "$PROFILE")" "$orig" > "$work/kb.txt"
    IFS= read -r first < "$work/kb.txt" || first=
    [ "$first" = 'Dict {' ] ||
      die 1 "keyMapBoundKeys of profile '$PROFILE' is not a dictionary; not touching it"
    build_map "$work/kb.txt" "$work/map.txt"
  fi
  while IFS=$'\t' read -r canon name val; do
    existing=''
    while IFS=$'\t' read -r mc mk; do
      if [ "$mc" = "$canon" ]; then existing=$mk; break; fi
    done < "$work/map.txt"
    if [ -z "$existing" ]; then
      n_add=$((n_add + 1))
      printf '%s\t%s\n' "$canon" "$val" >> "$work/add.txt"
      printf '  %-10s %-18s %-8s %s\n' "add" "$name" "$canon" "$(show "$val")"
      continue
    fi
    if get_value "$orig" "$PROFILE" "$existing" && [ "$GOT" = "$val" ]; then
      n_present=$((n_present + 1))
      printf '  %-10s %-18s %-8s %s\n' "present" "$name" "$canon" "$(show "$val")"
    else
      n_conflict=$((n_conflict + 1))
      if get_value "$orig" "$PROFILE" "$existing"; then
        cur=$(show "$GOT")
      else
        cur='(unreadable)'
      fi
      printf '  %-10s %-18s %-8s %s\n' "CONFLICT" "$name" "$canon" "left alone"
      warn "$name ($existing) is already bound to \"$cur\"; the table wants \"$(show "$val")\". Left unchanged."
    fi
  done < "$work/table.txt"
}

# ------------------------------------------------------------------------------------------
# Apply
# ------------------------------------------------------------------------------------------

# dump_sorted PLIST OUT: every line PlistBuddy prints for the whole file, sorted (dictionary
# order is not stable, so compare as sets of lines). Bytes that aren't printable ASCII (ESC,
# NUL and high bytes inside data blobs) become "?" so sort and comm can't trip over them; the keys
# we add are compared byte-exact separately, by verify().
dump_sorted() {
  "$PB" -c 'Print' "$1" 2>/dev/null | LC_ALL=C tr -c '[:print:]\n' '?' | LC_ALL=C sort > "$2"
  [ -s "$2" ] || die 5 "PlistBuddy printed nothing for $1; nothing was changed"
}

# verify PLIST LABEL: every added key reads back exactly, and nothing that was in the original
# is missing or changed (checked against the whole plist, not just this profile).
verify() {
  local f=$1 label=$2 key val lost gained want
  while IFS=$'\t' read -r key val; do
    if ! get_value "$f" "$PROFILE" "$key" || [ "$GOT" != "$val" ]; then
      printf '%s: check failed (%s): key %s does not read back as expected\n' "$PROG" "$label" "$key" >&2
      return 1
    fi
  done < "$work/add.txt"
  dump_sorted "$f" "$work/after.sorted"
  lost=$(LC_ALL=C comm -23 "$work/before.sorted" "$work/after.sorted" | wc -l | tr -d ' ')
  gained=$(LC_ALL=C comm -13 "$work/before.sorted" "$work/after.sorted" | wc -l | tr -d ' ')
  want=$n_add
  if [ "$lost" != 0 ]; then
    printf '%s: check failed (%s): %s existing line(s) of the preferences changed or vanished, e.g.:\n' "$PROG" "$label" "$lost" >&2
    LC_ALL=C comm -23 "$work/before.sorted" "$work/after.sorted" | head -n 5 | sed 's/^/    /' >&2
    return 1
  fi
  if [ "$gained" != "$want" ]; then
    printf '%s: check failed (%s): expected %s new line(s), found %s\n' "$PROG" "$label" "$want" "$gained" >&2
    return 1
  fi
  return 0
}

apply_changes() {
  local edit=$work/edit.plist ts bak key val kb
  kb=$(kb_path "$PROFILE")
  dump_sorted "$work/orig.plist" "$work/before.sorted"

  ts=$(date +%Y%m%d-%H%M%S)
  bak=$HOME/Library/Preferences/$DOMAIN.plist.ned-backup-$ts
  [ ! -e "$bak" ] || bak=$bak-$$
  mkdir -p "${bak%/*}"
  cp "$work/orig.plist" "$bak" || die 1 "can't write backup $bak"
  echo "Backup of the current Terminal preferences: $bak"
  echo "To undo: quit Terminal.app, then run:  defaults import $DOMAIN '$bak'"

  cp "$work/orig.plist" "$edit"
  have_keymap "$edit" "$PROFILE" || die 3 "profile '$PROFILE' has no saved keyMapBoundKeys; nothing was changed"
  while IFS=$'\t' read -r key val; do
    "$PB" -c "Add $kb:'$key' string '$val'" "$edit" ||
      die 5 "PlistBuddy could not add $key; nothing was changed"
  done < "$work/add.txt"
  plutil -convert binary1 "$edit" || die 5 "plutil could not convert the edited copy; nothing was changed"
  plutil -lint "$edit" >/dev/null || die 5 "the edited copy is not a valid plist; nothing was changed"
  verify "$edit" "edited copy" || die 5 "safety check failed on the edited copy; nothing was changed"

  defaults import "$DOMAIN" "$edit" ||
    die 5 "'defaults import' failed; restore with: defaults import $DOMAIN '$bak'"

  snapshot "$work/after.plist"
  if ! verify "$work/after.plist" "after import"; then
    printf '%s: the preferences read back differently than expected after the import.\n' "$PROG" >&2
    printf '%s: restore with: defaults import %s '"'%s'"'  (quit Terminal.app first)\n' "$PROG" "$DOMAIN" "$bak" >&2
    exit 5
  fi
  echo "Verified: the $n_add new key(s) read back from the live preferences and nothing else changed."
}

notify() {
  osascript -e "display notification \"$1\" with title \"macos-add-keys\"" >/dev/null 2>&1 || true
}

# ------------------------------------------------------------------------------------------
# main
# ------------------------------------------------------------------------------------------

for arg in "$@"; do
  case $arg in
    --help) usage; exit 0 ;;
  esac
done

while getopts 'p:f:hH' opt; do
  case $opt in
    p) PROFILE=$OPTARG ;;
    f) TSV=$OPTARG ;;
    h) usage; exit 0 ;;
    H) HELPER=1 ;;           # internal: the detached helper
    *) usage >&2; exit 1 ;;
  esac
done
shift $((OPTIND - 1))
if [ $# -ne 0 ]; then
  usage >&2
  exit 1
fi
if [ -z "$TSV" ]; then
  TSV=$SCRIPT_DIR/macos-add-keys.tsv
else
  case $TSV in
    /*) ;;
    *)  TSV=$PWD/$TSV ;;
  esac
fi

[ "$(uname -s)" = Darwin ] || die 1 "this script edits macOS Terminal.app preferences and only runs on macOS"
[ -x "$PB" ] || die 1 "$PB not found"
[ -r "$TSV" ] || die 1 "can't read key table: $TSV"
case $PROFILE in
  *\'*|*:*) die 1 "profile names containing ' or : are not supported: $PROFILE" ;;
esac

work=$(mktemp -d "${TMPDIR:-/tmp}/macos-add-keys.XXXXXX") || die 1 "can't create a temp folder"
trap cleanup EXIT

if [ "$HELPER" = 1 ]; then
  echo "=== $(date) helper started, waiting for Terminal.app to quit (profile '$PROFILE') ==="
  i=0
  while terminal_running; do
    i=$((i + 1))
    if [ "$i" -ge "$WAIT_SECS" ]; then
      echo "gave up waiting for Terminal.app to quit after 30 minutes; nothing was changed"
      notify "Terminal was not quit within 30 minutes; no keys were added."
      exit 1
    fi
    sleep 1
  done
  sleep 1
fi

# Check everything now (the helper checks again, on fresh preferences, after Terminal quits).
snapshot "$work/orig.plist"
parse_table "$TSV" "$work/table.txt"

if [ -z "$PROFILE" ]; then
  detect_profile
  echo "Profile: $PROFILE (from the $PROFILE_SRC)"
  case $PROFILE_SRC in
    *"because"*) echo "  (use -p Profile to pick a different profile)" ;;
  esac
else
  echo "Profile: $PROFILE"
fi
case $PROFILE in
  *\'*|*:*) die 1 "profile names containing ' or : are not supported: $PROFILE" ;;
esac
if ! profile_exists "$work/orig.plist" "$PROFILE"; then
  warn "Terminal has no profile named '$PROFILE'. Check the name in Terminal > Settings > Profiles."
  exit 2
fi

if ! have_keymap "$work/orig.plist" "$PROFILE"; then
  cat >&2 <<EOF
$PROG: profile '$PROFILE' has no saved keyboard settings yet, so nothing was changed.
In Terminal > Settings > Profiles > $PROFILE > Keyboard, click "+" then "-",
then run this script again.
EOF
  exit 3
fi

echo "Key table: $TSV"
classify

if [ "$n_add" = 0 ]; then
  echo "Summary: added 0, already present $n_present, skipped-conflict $n_conflict - nothing to do."
  exit 0
fi

if [ "$HELPER" = 0 ] && terminal_running; then
  mkdir -p "$HOME/Library/Logs"
  log=$HOME/Library/Logs/macos-add-keys.log
  nohup "${BASH:-/bin/bash}" "$SELF" -H -p "$PROFILE" -f "$TSV" >> "$log" 2>&1 < /dev/null &
  disown "$!" 2>/dev/null || true
  cat <<EOF
Plan: would add $n_add, already present $n_present, skipped-conflict $n_conflict.
Quit Terminal (Cmd-Q) to apply; keys take effect when you reopen it.
(log: $log)
EOF
  exit 0
fi

apply_changes
echo "Summary: added $n_add, already present $n_present, skipped-conflict $n_conflict"
echo "The keys take effect in new Terminal windows."
if [ "$HELPER" = 1 ]; then
  notify "Added $n_add key(s) to Terminal profile $PROFILE. You can reopen Terminal."
fi
exit 0
