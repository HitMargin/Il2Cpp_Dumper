"""Check the committed diff, without flagging unchanged legacy build outputs."""

import os
import subprocess
import sys


def git(*args):
    return subprocess.check_output(["git", *args], stdin=subprocess.DEVNULL)


def paths(*args):
    return set(git(*args).split(b"\0")) - {b""}


def main():
    base = os.environ.get("BASE_SHA")
    if base and base != "0" * 40:
        # Do not silently check just the last commit if the push base is missing.
        base = git("rev-parse", "--verify", "--end-of-options", f"{base}^{{commit}}")
    else:
        # Manual runs and first pushes: use the first parent, or an empty tree.
        parents = git("rev-list", "--parents", "-n1", "HEAD").split()[1:]
        base = parents[0] if parents else git("hash-object", "-t", "tree", "--stdin")
    base = base.decode().strip()

    # Treat a rename into an ignored directory as an addition. Allow deletions.
    changed = paths(
        "diff", "--no-renames", "--name-only", "--diff-filter=AMT", "-z", base, "HEAD", "--"
    )
    ignored = paths("ls-files", "--cached", "--ignored", "--exclude-per-directory=.gitignore", "-z")
    blocked = sorted(changed & ignored)
    if blocked:
        print("Changes to ignored files are not allowed:", file=sys.stderr)
        for path in blocked:
            print(f"  {os.fsdecode(path)!r}", file=sys.stderr)
        return 1

    # Windows line endings are already present in this repository.
    return subprocess.call([
        "git", "-c", "core.whitespace=cr-at-eol", "diff", "--check", base, "HEAD", "--"
    ])


if __name__ == "__main__":
    try:
        sys.exit(main())
    except subprocess.CalledProcessError as error:
        sys.exit(f"Git {error.cmd[1]} failed. Check the comparison base and checkout history.")
