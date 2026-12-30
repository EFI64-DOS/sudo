# SPDX-License-Identifier: MIT
from pathlib import Path
import sys
import re

root = Path(__file__).parent / "upstream"
out = Path(sys.argv[1])
out.mkdir(exist_ok=True)
version = re.search(r"^AC_INIT\(\[sudo\],\s*\[([^]]+)\]", (root / "configure.ac").read_text(), re.M)
if not version:
    sys.exit("Cannot determine sudo version from upstream/configure.ac")
(out / "sudo_version.h").write_text(f'#define SUDO_VERSION "{version[1]}"\n')

for path in ("plugins/sudoers/find_path.c", "plugins/sudoers/goodpath.c",
             "plugins/sudoers/rationalize.c", "lib/util/strsplit.c",
             "lib/util/basename.c", "src/exec_common.c"):
    source = (root / path).read_text()
    # Retain the upstream notices. Replace host configuration and plugin
    # headers with the native static port's declarations.
    start = source.index("#include")
    if path == "src/exec_common.c":
        body = source[source.index("/*\n * Like execve"):]
        start_flags = body.index("    /* Modify the environment")
        body = body[:start_flags] + """    if (flags || intercept_fd != -1 || fd != -1) {
        errno = ENOTSUP;
        return -1;
    }
""" + body[body.index("#ifdef HAVE_FEXECVE"):]
        body = body.replace("reallocarray(NULL,", "calloc(")
    else:
        body = source[source.index("\n", source.rindex("#include")):]
    (out / Path(path).name).write_text(source[:start] + '#include "edos_sudo.h"\n' + body)
