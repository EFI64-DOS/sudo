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

Run `sudo whoami`, `sudo -i` for a root shell in /home/root, or `sudo -s`
to keep the current working directory. Use `sudo -l` to check access or
`sudo -v` to authenticate. Each invocation authenticates independently.
Only root is supported as a target. Root callers need no password.

The kernel checks the invoking UID's password against /etc/shadow and
requires explicit membership in the admin row in /etc/group. The following
is the complete policy installed by Setup in /etc/sudoers.

```
Defaults pwfeedback
root ALL=(ALL:ALL) ALL
%admin ALL=(ALL:ALL) ALL
```

Keep /etc and these files owned by root. The sudoers file accepts modes
0440 or 0600. With `Defaults pwfeedback`, sudo prints one asterisk per
typed password character on the console. Backspace removes the last one.
This reveals the password length. Remove the line or use
`Defaults !pwfeedback` to hide input. Other prompts remain unchanged.
Only these defaults, the two principals above, the ALL command grant,
blank lines and full-line comments are supported. Unsupported rules deny
non-root access. Do not use includes, aliases, command restrictions or
NOPASSWD. There are no dynamic plugins, timestamp cache, sudoedit or PTY
monitor. Membership grants full root access.

The EDOS adapter is MIT licensed. The selected upstream files retain their
ISC notices. See upstream/LICENSE.md for the upstream distribution terms.
