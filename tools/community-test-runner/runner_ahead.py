"""The builds of the next pull requests, fetched while the tests before them run (tapir_test_runner.run_pass).

A build is about 6 MB and takes some ten seconds, in which the Archicad that would test it only waits. One thread goes
through the pass's pull requests in their order and keeps the next builds in memory, at most a few that no test has
begun with yet. It only saves time: a test still asks GitHub which build belongs to the commit it tests, takes the one
kept here only when it is exactly that one (GitHub's id of it), and fetches it itself in every other case."""
from __future__ import annotations

import contextlib
import threading
from concurrent.futures import Future
from typing import Any, Callable, Iterator


class Ahead:
    """with Ahead (...) as ahead: ... with ahead.test_of (number): the test of that pull request.

    wanted(pull, ac): whether the pass will test it on that version. room: how many pull requests' builds wait."""

    def __init__(self, gh: Any, pulls: list[dict], acs: list[dict], wanted: Callable[[dict, dict], bool], room: int):
        self.gh, self.pulls, self.acs, self.wanted, self.room = gh, list(pulls), acs, wanted, max(1, room)
        self.change = threading.Condition()
        self.begun: set[int] = set()
        self.waiting: dict[int, list[int]] = {}  # pull request -> the ids of its builds that are kept
        self.closed = False
        self.thread = threading.Thread(target=self._run, name="builds ahead", daemon=True)

    def __enter__(self) -> Ahead:
        if self.pulls:
            self.thread.start()
        return self

    def __exit__(self, *exc: object) -> None:
        with self.change:
            self.closed = True
            self.change.notify_all()
            for number in list(self.waiting):
                self._forget(number)

    @contextlib.contextmanager
    def test_of(self, number: int) -> Iterator[None]:
        with self.change:
            self.begun.add(number)
            self.change.notify_all()
        try:
            yield
        finally:
            with self.change:
                self._forget(number)  # one the test did not use, as the pull request has a newer commit

    def _forget(self, number: int) -> None:
        for artifact in self.waiting.pop(number, []):
            self.gh.ahead.pop(artifact, None)

    def _room(self) -> bool:
        return self.closed or len(set(self.waiting) - self.begun) < self.room

    def _run(self) -> None:
        for pull in self.pulls:
            with self.change:
                self.change.wait_for(self._room)
                if self.closed:
                    return
            for ac in self.acs:
                if self.closed or pull["number"] in self.begun:
                    break
                try:
                    self._fetch(pull, ac)
                except Exception:  # noqa: BLE001 - the test fetches it itself, and says what is wrong
                    continue

    def _fetch(self, pull: dict, ac: dict) -> None:
        if not self.wanted(pull, ac):
            return
        run = self.gh.build_run(pull["head"]["sha"])
        artifact = self.gh.addon_artifact(run["id"], ac["version"]) if run else None
        if artifact is None:
            return
        build: Future = Future()
        with self.change:
            if self.closed or pull["number"] in self.begun:
                return  # its test fetches it now
            self.gh.ahead[artifact["id"]] = build
            self.waiting.setdefault(pull["number"], []).append(artifact["id"])
        try:
            build.set_result(self.gh._request(artifact["archive_download_url"], raw=True))
        except BaseException as exc:  # noqa: BLE001 - whoever waits for it must not wait for good
            build.set_exception(exc)
