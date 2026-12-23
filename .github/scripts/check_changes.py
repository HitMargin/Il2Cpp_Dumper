"""Check the committed diff, without flagging unchanged legacy build outputs."""

import os
import subprocess
import sys
import tempfile


def git(*args, env=None, data=b""):
    return subprocess.check_output(["git", *args], env=env, input=data)


def paths(*args, env=None):
    return set(git(*args, env=env).split(b"\0")) - {b""}


def ignored_paths(head):
    # ls-files reads tracked paths from the index and ignore rules from disk.
    # Populate both from the same commit, checking out only the .gitignore files.
    with tempfile.TemporaryDirectory() as tmp:
        worktree = os.path.join(tmp, "tree")
        os.mkdir(worktree)
        env = dict(os.environ, GIT_INDEX_FILE=os.path.join(tmp, "index"), GIT_WORK_TREE=worktree)
        git("read-tree", "--no-sparse-checkout", head, env=env)
        rules = git("ls-files", "-z", "--", ":(glob)**/.gitignore", env=env)
        git("checkout-index", "--stdin", "-z", env=env, data=rules)
        return paths("ls-files", "--cached", "--ignored", "--exclude-per-directory=.gitignore",
                     "-z", env=env)


def main():
    head, *parents = git("rev-list", "--parents", "-n1", "HEAD").decode().split()
    base = os.environ.get("BASE_SHA")
    if base and base != "0" * 40:
        # Do not silently check just the last commit if the push base is missing.
        base = git("rev-parse", "--verify", "--end-of-options", f"{base}^{{commit}}").decode().strip()
    elif parents:
        base = parents[0]
    else:
        # rev-list hides parents at shallow boundaries. Only a real root gets the empty tree.
        headers = git("cat-file", "commit", head).partition(b"\n\n")[0]
        if b"\nparent " in headers:
            sys.exit("Missing HEAD parent in shallow checkout. Run 'git fetch --deepen=1' and retry.")
        base = git("hash-object", "-t", "tree", "--stdin").decode().strip()

    # Treat a rename into an ignored directory as an addition. Allow deletions.
    changed = paths(
        "diff", "--no-renames", "--name-only", "--diff-filter=AMT", "-z", base, head, "--"
    )
    blocked = sorted(changed & ignored_paths(head))
    if blocked:
        print("Changes to ignored files are not allowed:", file=sys.stderr)
        for path in blocked:
            print(f"  {os.fsdecode(path)!r}", file=sys.stderr)
        return 1

    # Windows line endings are already present in this repository.
    return subprocess.call([
        "git", "-c", "core.whitespace=cr-at-eol", "diff", "--check", base, head, "--"
    ])


if __name__ == "__main__":
    try:
        sys.exit(main())
    except subprocess.CalledProcessError as error:
        sys.exit(f"Git {error.cmd[1]} failed. Check the comparison base and checkout history.")
