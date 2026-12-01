---
title: WISP
section: 1
header: Wisp Manual
footer: wisp
---

# NAME

wisp - desktop shell for Arch Linux and Hyprland

# SYNOPSIS

**wisp** [*options*] [*command*]

**wisp** **run**

**wisp** **open** | **close** | **toggle** *target*

**wisp** **log** [**head** | **tail** | **clear**] [*n*]

# DESCRIPTION

**wisp** is a personal desktop shell built on Quickshell. The **wisp** executable is the command line interface, process supervisor, and owner of configuration and logging. The user interface itself is a Quickshell configuration, which **wisp** starts and supervises as a child process.

Running **wisp run** starts the shell. All other commands talk to an already running instance, either by signalling the supervisor or by forwarding a request to Quickshell's IPC.

Running **wisp** with no command, or with an unrecognized command, prints the usage text.

# COMMANDS

**run**
:   Launch the bar. Runs in the foreground unless **-d** is given.

**kill**
:   Stop a running wisp instance.

**reload**
:   Restart the Quickshell process of a running wisp instance. The configuration file is read again, so this is how config changes are applied.

**status**
:   Show the status of the running shell.

doctor
:   Check with Wisp to see if all dependencies are installed.

**log** [**head** | **tail** | **clear**] [*n*]
:   Print or manage the log file. With no argument, the last 15 lines are shown. **head** prints the first *n* lines and **tail** prints the last *n* lines, where *n* defaults to 15. **clear** truncates the log file. Output is colorized only when standard output is a terminal, so the command is safe to pipe into other tools.

**open** *target*
:   Open a widget or popup, for example **wisp open themeSwitcher**.

**close** *target*
:   Close a widget or popup, for example **wisp close calendar**.

**toggle** *target*
:   Toggle a widget or popup, for example **wisp toggle themeSwitcher**.

**targets**
:   List the targets that can be used with **open**, **close**, and **toggle**.

**lock**
:   Lock the screen.

# OPTIONS

**-d**, **\--disown**
:   Return control to the invoking shell immediately and keep running detached. Has no effect when no command is given.

**-f** *dir*
:   Directory containing *shell.qml*. Defaults to the installed QML tree, normally */usr/share/wisp/qml*.

**-m** *dir*
:   Extra QML module import path, checked before the installed modules. Useful for testing an unreleased build without installing it, for example **-m build/qml** together with **-f**.

**-c** *file*
:   Path to *config.json*. Defaults to *\$XDG_CONFIG_HOME/wisp/config.json*, or *\~/.config/wisp/config.json*.

**-C** *file*
:   Path to *colors.json*. The default is shown in the output of **wisp \--help**.

**-h**, **\--help**
:   Show the help message and exit.

**-v**, **\--version**
:   Show version, build date, and commit hash, then exit.

Relative paths given to **-f**, **-c**, **-C**, and **-m** are converted to absolute paths.

# EXAMPLES

Launch the bar in the foreground:

:   `wisp run`

Launch the bar and detach immediately:

:   `wisp -d run`

Open or close the theme switcher:

:   `wisp toggle themeSwitcher`

Apply configuration changes without stopping wisp:

:   `wisp reload`

Show the last 50 lines of the log:

:   `wisp log tail 50`

Run a development build without installing it:

:   `wisp -f ./qml -m ./build/qml run`

# FILES

*\~/.config/wisp/config.json*
:   User configuration, or *\$XDG_CONFIG_HOME/wisp/config.json* when **XDG_CONFIG_HOME** is set. A missing file, missing keys, wrong types, or a parse error fall back to defaults with a logged warning, and never prevent startup.

*\~/.local/state/wisp/wisp.log*
:   Log file, or *\$XDG_STATE_HOME/wisp/wisp.log* when **XDG_STATE_HOME** is set. A file larger than 5 MB is renamed to *wisp.log.old* when wisp starts. Quickshell's own output is written to the same file.

*/usr/share/wisp/*
:   Installed QML tree, scripts, assets, and example data.

# ENVIRONMENT

**XDG_CONFIG_HOME**
:   Base directory for the user configuration. Defaults to *\~/.config*.

**XDG_STATE_HOME**
:   Base directory for the log file. Defaults to *\~/.local/state*.

**HOME**
:   Used to locate the defaults above.

Before starting Quickshell, wisp exports its configuration values and the QML import path to the child process as environment variables. These are an internal interface and are not intended to be set by hand.

# SIGNALS

The supervisor process responds to **SIGTERM** by shutting down and to **SIGUSR1** by reloading. The **kill** and **reload** commands send these signals. Signals are never sent directly to Quickshell.

# EXIT STATUS

**0**
:   Success.

**1**
:   An error occurred, such as an invalid option, a missing argument, or an unreadable log file.

For **open**, **close**, **toggle**, **targets**, and **lock**, the exit status is that of the underlying **qs** invocation.

# BUGS

Wisp is built for one specific system and other setups are not supported. Report problems at <https://github.com/ryanamatt/Wisp>.

# SEE ALSO

**quickshell**(1), **hyprctl**(1), **pandoc**(1)

Further documentation is in the project repository: *docs/architecture.md*, *docs/features.md*, and *docs/theming.md*.

# LICENSE

MIT License. Icons are Google Material Symbols, licensed under Apache 2.0.
