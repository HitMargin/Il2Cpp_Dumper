"""Exercise the change checker in disposable local Git repositories."""

import os
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest


CHECKER = Path(__file__).resolve().with_name("check_changes.py")


class ChangeChecks(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        root = Path(temp.name).resolve()
        self.repo = root / "repo"
        self.shallow = root / "shallow"
        self.repo.mkdir()
        self.env = {k: v for k, v in os.environ.items() if not k.startswith("GIT_")}
        # Android shared storage can report a different owner for these two repositories.
        self.env.update(
            GIT_CONFIG_GLOBAL=os.devnull,
            GIT_CONFIG_NOSYSTEM="1",
            GIT_CONFIG_COUNT="2",
            GIT_CONFIG_KEY_0="safe.directory",
            GIT_CONFIG_VALUE_0=str(self.repo),
            GIT_CONFIG_KEY_1="safe.directory",
            GIT_CONFIG_VALUE_1=str(self.shallow),
        )
        self.git("init", "-q")
        self.git("config", "user.name", "CI Test")
        self.git("config", "user.email", "ci@example.invalid")

    def git(self, *args):
        return subprocess.check_output(
            ["git", *args], cwd=self.repo, env=self.env, text=True
        ).strip()

    def commit(self, files):
        for name, content in files.items():
            path = self.repo / name
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_text(content, encoding="utf-8")
        self.git("add", "-f", ".")
        self.git("commit", "-qm", "fixture")
        return self.git("rev-parse", "HEAD")

    def check(self, status, base="", repo=None):
        result = subprocess.run(
            [sys.executable, CHECKER], cwd=repo or self.repo,
            env=dict(self.env, BASE_SHA=base), capture_output=True, text=True,
        )
        self.assertEqual(result.returncode, status, result.stdout + result.stderr)
        return result.stderr

    def test_consecutive_push_ranges(self):
        first = self.commit({".gitignore": "build/\n"})
        second = self.commit({"build/output": "generated\n"})
        self.assertIn("build/output", self.check(1, first))
        self.commit({"source": "clean\n"})
        self.check(0, second)
        self.assertIn("build/output", self.check(1, first))

    def test_staged_deletion_cannot_hide_committed_file(self):
        self.commit({".gitignore": "*.bak\n", "file.bak": "backup\n"})
        self.git("rm", "--cached", "file.bak")
        self.assertIn("file.bak", self.check(1, "0" * 40))
        self.assertEqual(self.git("diff", "--cached", "--name-status"), "D\tfile.bak")

    def test_committed_nested_rules(self):
        self.commit({"app/.gitignore": "/build/\n"})
        self.commit({"app/build/result": "generated\n", "app/source": "clean\n"})
        rules = self.repo / "app/.gitignore"
        rules.write_text("/source\n", encoding="utf-8")
        self.git("add", "app/.gitignore")
        errors = self.check(1)
        self.assertIn("app/build/result", errors)
        self.assertNotIn("app/source", errors)
        self.assertEqual(rules.read_text(encoding="utf-8"), "/source\n")

    def test_untracked_rules_cannot_block_committed_file(self):
        self.commit({"source": "clean\n"})
        (self.repo / ".gitignore").write_text("source\n", encoding="utf-8")
        self.check(0)

    def test_shallow_boundary_requires_parent(self):
        self.commit({"legacy": "trailing space \n"})
        self.commit({"source": "clean\n"})
        self.git("clone", "-q", "--depth=1", self.repo.as_uri(), self.shallow)
        self.assertIn("--deepen=1", self.check(1, repo=self.shallow))
        self.git("-C", self.shallow, "fetch", "-q", "--deepen=1")
        self.check(0, repo=self.shallow)


if __name__ == "__main__":
    unittest.main()
