"""Retry only unassigned macOS jobs in the current Vita3K games build."""

import argparse
import json
import os
from datetime import datetime, timedelta, timezone
from urllib.request import Request, urlopen

MAC = {"Desktop (macos-arm64)", "Desktop (macos-x64)"}
MAX_ATTEMPTS = 10
MAX_AGE = timedelta(hours=24)


def api(path, method="GET"):
    request = Request("https://api.github.com/repos/vita-recomps/Vita3K/" + path,
                      headers={"Authorization": "Bearer " + os.environ["GITHUB_TOKEN"]},
                      method=method)
    with urlopen(request, timeout=30) as response:
        if method == "GET":
            return json.load(response)


def retry(dry_run, now, call=api):
    runs = call("actions/workflows/c-cpp.yml/runs?branch=games&event=push&per_page=1")
    if not runs["workflow_runs"]:
        return "No games build"
    run = runs["workflow_runs"][0]
    if run["status"] != "completed" or run["conclusion"] not in ("failure", "cancelled"):
        return "Latest build is active or did not fail"
    created = datetime.fromisoformat(run["created_at"].replace("Z", "+00:00"))
    if now - created >= MAX_AGE or run["run_attempt"] >= MAX_ATTEMPTS:
        return "Retry window or attempt limit reached"

    path = f"actions/runs/{run['id']}"
    data = call(path + "/jobs?filter=latest&per_page=100")
    if len(data["jobs"]) != data["total_count"]:
        return "Incomplete job list"
    targets = []
    for job in data["jobs"]:
        if job["conclusion"] in ("success", "skipped"):
            continue
        if (job["name"] not in MAC or job["conclusion"] != "cancelled"
                or job["steps"] or job["runner_name"]):
            return "Not a runner shortage: " + job["name"]
        notices = call(f"check-runs/{job['id']}/annotations")
        if not any("job was not acquired by runner of type hosted" in
                   note["message"].lower() for note in notices):
            return "No hosted runner acquisition error: " + job["name"]
        targets.append(job["name"])
    if not targets:
        return "No cancelled Mac jobs"
    if call("git/ref/heads/games")["object"]["sha"] != run["head_sha"]:
        return "Branch has advanced"
    latest = call(path)
    if latest["status"] != "completed" or latest["run_attempt"] != run["run_attempt"]:
        return "Another retry has started"
    summary = f"{run['html_url']} attempt {run['run_attempt'] + 1}: {', '.join(targets)}"
    if dry_run:
        return "Would retry " + summary
    call(path + "/rerun-failed-jobs", "POST")
    return "Requested retry " + summary


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--dry-run", action="store_true")
    print(retry(parser.parse_args().dry_run, datetime.now(timezone.utc)))
