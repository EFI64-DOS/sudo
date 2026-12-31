# sudo for EFI64-DOS

Build the `SUDO.EXE` target from the combined system build. Setup installs
`/bin/SUDO.EXE` as a required ordinary executable. CMake uses the checkout
in `upstream/` or fetches the pinned revision from sudo-project/sudo.
`prepare.py` writes adapted sources into the build directory.

This focused port uses upstream sudoers path lookup, executable checks,
path normalization, string helpers and the upstream execve path. The EDOS
frontend uses a foreground console, masked or hidden password input and the kernel
account service. It searches `/usr/bin:/bin`, tries the native .exe suffix,
and supplies a clean root environment. There is no setuid executable bit.

Run `sudo whoami` to execute a command as root. Options following the
command belong to that command. For example, `sudo uname --version`
asks uname for its version.

| Option | Behavior |
| --- | --- |
| `-V`, `--version` | Print the upstream version from `configure.ac` and identify the EFI64-DOS port without authentication. |
| `-h`, `--help` | Show available options without authentication. |
| `-v`, `--validate` | Check credentials and exit silently on success. |
| `-l`, `--list` | Check authorization and report the allowed commands. |
| `-n`, `--non-interactive` | Fail instead of prompting when authentication is required. |
| `-i`, `--login` | Start a root shell in `/home/root`. |
| `-s`, `--shell` | Start a root shell in the current directory. |
| `-u root`, `--user=root` | Select the root target explicitly. |

Only root is supported as a target. Root callers need no password.
Each invocation authenticates independently. Successful validation does
not cache credentials for the next invocation.

The kernel checks the invoking UID's password against /etc/shadow and
requires explicit membership in the admin row in /etc/group. The following
is the complete policy installed by Setup in /etc/sudoers.

```
Defaults pwfeedback
Defaults lecture = once
root ALL=(ALL:ALL) ALL
%admin ALL=(ALL:ALL) ALL
```

Keep /etc and these files owned by root. The sudoers file accepts modes
0440 or 0600. With `Defaults pwfeedback`, sudo prints one asterisk per
typed password character on the console. Backspace removes the last one.
This reveals the password length. Remove the line or use
`Defaults !pwfeedback` to hide input. Other prompts remain unchanged.
With `Defaults lecture = once`, sudo displays a reminder before the password
prompt until the user first authenticates successfully. The kernel records
that event in a root-owned `/etc/.sudo-lectured-UID` file. Removing that
file resets the reminder for that UID.
Only these defaults, the two principals above, the ALL command grant,
blank lines and full-line comments are supported. Unsupported rules deny
non-root access. Do not use includes, aliases, command restrictions or
NOPASSWD. There are no dynamic plugins, timestamp cache, sudoedit or PTY
monitor. Membership grants full root access.

The EDOS adapter is MIT licensed. The selected upstream files retain their
ISC notices. See upstream/LICENSE.md for the upstream distribution terms.
