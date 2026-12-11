# Ned README.md

Last updated 2026/12/10
Copyright (c) 2026 Drew Gislason

## 1 - Introducing Ned

The New Editor, Ned, is an open source code programming editor designed to work well inside a
terminal or shell (e.g. bash, zsh, SSH).

If you are familiar with text editors like Visual Studio Code or Sublime Text, you will be instantly
familiar with Ned. Those editors can't run in a text only terminal, but Ned can.

The Ned editor was originally created in the 1980s by a couple of college kids (Kevin and Drew) over
a few weekends in a cabin by the lake. This version has been completely rewritten.

Some notable features of Ned are:

* Full-screen text editor for Linux, macOS and Windows WSL terminals (bash, zsh, etc...)
* Uses ANSI codes for cursor positioning and colors
* Full-featured editor (cut, copy, paste, syntax highlighting, undo, redo)
* Optionally use multiple workspaces (lists of files, project folders, settings, etc...)
* Supports color themes, including natural, dark mode, monochrome, 1980s green, ned classic
* Next/previous error and function commands
* Remappable hot-keys for user preference
* Supports ASCII and binary

<img src="https://drewagislason.github.io/ned/docs/NedMainScreen.png" alt="ned" width="512"/>

### 1.1 - Installing Ned

Ned is a C program, and builds under Linux, macOS and Windows WSL. To build Ned, you need a few tools on your sytem:

* Install Git - A common source code version control
* Install a C compiler and make (e.g. clang with via XCode install on macOS or gcc on Linux/WSL)

Clone the following two Git repositories into the same parent folder and run `make` in the
`ned/src/` folder:

```bash
$ mkdir my_git_repos
$ cd my_git_repos
$ git clone https://github.com/drewagislason/ned.git
$ git clone https://github.com/drewagislason/flylibc.git
$ cd ned/src/
$ make
$ ./ned ../README.md
```

### 1.2 - A First Look At Ned 

Try cursoring around inside the `README.md` markdown file. To see the full list of default keys and their key bindings, look in the Ned Manual, which is built into Ned. Press `F1` (function key 1) to bring up the Ned Manual as a read-only text document (so you don't accidentally change it). You can find "Key Bindings" by pressing `Ctrl-F` for find, then type the text "Key Bindings" and press return.

The try looking around in the Ned menus. Press `Alt-F` (aka `Option-F` on macOS) to bring you to the File Menu, from there you can open other files or quit Ned. Cursor left/right/up/down to navigate the menus. Press Esc to leave the menu system.

When you are done, press `Alt-Q` to quit Ned. If you've changed any files, it will ask if you want to save them.

### 1.3 - Adding Ned To Your Path

I like to have Ned available for editing any file, in any folder, while I'm in the terminal so I put Ned in my path. I like to keep all my custom tools in `~/bin` (that is, my `($HOME)/bin/` folder).

```bash
$ mkdir ~/bin
$ cp ned ~/bin # you might need sudo cp ned ~/bin depending on your system setup
```

### 1.4 - MacOS Keyboard Setup

All cursor keys should be available out of the box in a Linux terminal.

But on macOS, some keys like `Ctrl-Up` or `Alt-Down` (aka Option-Down) and their shift equivalents
aren't available to applications in the terminal by default. Ned still works fine with these
limitations, but it makes navigating code a little more clumsy.

To add the keys to the macOS terminal manually, go to Terminal/Settings/Profiles/Keyboard and add the key codes in the table below. It's one one-time setup. macOS seems to remember Terminal settings when you upgrade to a new OS.

Key Name         | Key Sequence
-----------------|-------------
Ctrl-Left        | \033[1;5D
Ctrl-Right       | \033[1;5C
Ctrl-Up          | \033[1;5A
Ctrl-Down        | \033[1;5B
Alt-Left         | \033[1;3D
Alt-Right        | \033[1;3C
Alt-Up           | \033[1;3A
Alt-Down         | \033[1;3B
Shift-Left       | \033[1;2D
Shift-Right      | \033[1;2C
Shift-Up         | \033[1;2A
Shift-Down       | \033[1;2B
Shift-Ctrl-Left  | \033[1;6D
Shift-Ctrl-Right | \033[1;6C
Shift-Ctrl-Up    | \033[1;6A
Shift-Ctrl-Down  | \033[1;6B
Shift-Alt-Left   | \033[1;4D
Shift-Alt-Right  | \033[1;4C
Shift-Alt-Up     | \033[1;4A
Shift-Alt-Down   | \033[1;4B

There is also a script which requires python3 installed. It works on my MacBookPro, but I don't guarantee it will work on your setup. You can try the script at `ned/scripts/add-macos-keys.sh`. Use at your own peril.

### 1.5 - Ned Folder Structure

Ned source code is organized as follows

folder      | description
----------- | -----------
/docs       | documentation
/inc        | header files for the source files
/src        | source files
/tools      | extra tools to build source

### 1.6 - Using Ned With SSH

On macOS:

```bash

# see: https://itprohelper.com/how-to-change-the-default-ssh-port-in-macos-using-terminal/
# check if SSH is up and running
sudo systemsetup -getremotelogin

# enable SSH server on this macOS machine
sudo launchctl load -w /System/Library/LaunchDaemons/ssh.plist

# disable SSH server on this macOS machine
sudo launchctl unload /System/Library/LaunchDaemons/ssh.plist

```

Then exit and restart your terminal or shell. Then run ssh.

```
ssh <youruser>@<yourHostOrIP> -p <yourNewPort>
# for example ssh drew@localhost -p 18765
```

## 2 - Release History

2026/12/10 - Ned 2.0.2  Added support for all the shift-cursor keys for selecting text
2026/12/07 - Ned 2.0.1  Made Ned compatible with flymake and flylibc
2022/04/14 - Ned 2.0    Initial release of this project
