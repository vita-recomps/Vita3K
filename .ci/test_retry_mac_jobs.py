import unittest
from datetime import datetime, timezone

from retry_mac_jobs import retry


class RetryTests(unittest.TestCase):
    def setUp(self):
        self.now = datetime(2026, 1, 2, tzinfo=timezone.utc)
        self.run = dict(id=1, head_sha="abc", status="completed", conclusion="failure",
                        created_at="2026-01-01T22:00:00Z", run_attempt=3, html_url="run")
        self.job = dict(id=2, name="Desktop (macos-x64)", conclusion="cancelled",
                        steps=[], runner_name="")
        self.jobs = [self.job, dict(name="Android", conclusion="success"),
                     dict(name="create-release", conclusion="skipped")]
        self.head = {"sha": "abc"}
        self.posts = []

    def call(self, path, method="GET"):
        if method == "POST":
            self.posts.append(path)
            return
        return {
            "actions/workflows/c-cpp.yml/runs": {"workflow_runs": [self.run]},
            "actions/runs/1/jobs": {"jobs": self.jobs, "total_count": len(self.jobs)},
            "check-runs/2/annotations": [
                {"message": "The job was not acquired by Runner of type hosted"}],
            "check-runs/3/annotations": [{"message": "Cancelled by user"}],
            "git/ref/heads/games": {"object": self.head},
            "actions/runs/1": self.run,
        }[path.split("?")[0]]

    def test_capacity(self):
        self.assertIn("Would retry", retry(True, self.now, self.call))
        self.assertEqual(self.posts, [])
        retry(False, self.now, self.call)
        self.assertEqual(self.posts, ["actions/runs/1/rerun-failed-jobs"])

    def test_exclusions(self):
        for obj, change in [
            (self.job, dict(id=3)), (self.job, dict(steps=["build"])),
            (self.job, dict(runner_name="assigned")), (self.job, dict(name="Android")),
            (self.job, dict(conclusion="failure")), (self.jobs[1], dict(conclusion="failure")),
            (self.head, dict(sha="new")), (self.run, dict(run_attempt=10)),
            (self.run, dict(created_at="2026-01-01T00:00:00Z")),
            (self.run, dict(status="in_progress")),
        ]:
            with self.subTest(change=change):
                original = obj.copy()
                obj.update(change)
                retry(False, self.now, self.call)
                obj.update(original)
                self.assertEqual(self.posts, [])
