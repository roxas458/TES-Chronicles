"""One host and three independent real LAN-client processes on IPv4 loopback.

Usage: python party_process_test.py <party_peer executable> <campaign assets>
Each child's stdin is only a local controller. Gameplay never travels over pipes:
peers run their own Session/PartyNet, read the pack from disk and communicate by TCP.
"""
import contextlib
import dataclasses
import pathlib
import queue
import shutil
import subprocess
import sys
import tempfile
import threading
import time


@dataclasses.dataclass
class State:
    slot: int
    ready: int
    active: int
    port: int
    region: int
    clock: int
    stage: int
    allegiance: int
    gears: int
    chest: int
    avatars: list

    @property
    def count(self):
        return sum(a[0] for a in self.avatars)


def parse(record):
    words = record.split()
    if len(words) != 27 or words[0] != "STATE":
        raise RuntimeError("Unexpected peer output: %r" % record)
    rest = words[11:]
    avatars = [(int(rest[i]), float(rest[i+1]), float(rest[i+2]), int(rest[i+3])) for i in range(0, 16, 4)]
    return State(*map(int, words[1:11]), avatars)


class Peer:
    def __init__(self, exe, assets, mode, port):
        self.p = subprocess.Popen([exe, assets, mode, str(port)], stdin=subprocess.PIPE, stdout=subprocess.PIPE,
                                  text=True, bufsize=1)  # stderr inherited (useful in CTest failure logs).
        self.lines = queue.Queue()

        def read():
            try:
                for line in self.p.stdout:
                    self.lines.put(line)
            finally:
                self.lines.put(None)

        self.reader = threading.Thread(target=read, daemon=True)
        self.reader.start()
        self.state = None

    def send(self, command):
        self.p.stdin.write(command + "\n")
        self.p.stdin.flush()

    def receive(self):
        try:
            line = self.lines.get(timeout=4)
        except queue.Empty:
            raise TimeoutError("No response from peer pid %d" % self.p.pid)
        if line is None:
            raise RuntimeError("Peer exited; previous state: %r" % self.state)
        self.state = parse(line)
        return self.state

    def command(self, cmd):
        self.send(cmd)
        return self.receive()

    def dispose(self):
        if self.p.poll() is None:
            self.p.kill()
        self.p.wait(timeout=3)
        self.reader.join(timeout=1)
        self.p.stdin.close()
        self.p.stdout.close()


def run(exe, assets):
    peers = []
    deadline = time.monotonic() + 33

    def spawn(mode, port, pack=assets):
        p = Peer(exe, pack, mode, port)
        cleanup.callback(p.dispose)
        peers.append(p)
        p.receive()
        return p

    def pulse(ticks=6):
        if time.monotonic() > deadline:
            raise TimeoutError("Test deadline exceeded")
        for p in peers:
            p.send("PULSE %d" % ticks)
        for p in peers:
            p.receive()

    def until(check, label):
        for _ in range(115):
            if check():
                return
            pulse()
        raise AssertionError("%s: last observations %r" % (label, [p.state for p in peers]))

    def all_ready(n):
        return all(p.state.ready and p.state.count == n for p in peers)

    def verify(condition, message):
        if not condition:
            raise AssertionError("%s: %r" % (message, [p.state for p in peers]))

    with contextlib.ExitStack() as cleanup:
        host = spawn("host", 0)
        port = host.state.port
        verify(port > 0, "host should report the chosen ephemeral TCP port")
        # A normal client with a differently edited, otherwise valid pack must not
        # reserve a player slot. No custom packets or synthetic sockets are used.
        alternate = pathlib.Path(cleanup.enter_context(tempfile.TemporaryDirectory())) / "assets"
        shutil.copytree(assets, alternate)
        choices = alternate / "choices.txt"
        choices.write_bytes(choices.read_bytes().replace(b"Support the tonal research", b"Back the tonal research"))
        incompatible = spawn("join", port, str(alternate))
        until(lambda: not incompatible.state.active, "different campaign pack rejected")
        verify(not incompatible.state.ready and host.state.count == 1, "mismatched pack occupied a slot")
        peers.remove(incompatible)
        incompatible.send("CLOSE")
        verify(incompatible.p.wait(timeout=3) == 0, "rejected guest closes cleanly")
        a = spawn("join", port)
        until(lambda: all_ready(2), "first guest joins")
        one = a.state.slot
        verify(host.state.slot == 0 and one in (1, 2, 3), "host and guest identities")
        home = host.state.avatars[0][1:3]
        start_x = host.state.avatars[one][1]
        a.command("MOVE 1 0")
        until(lambda: 130 <= host.state.avatars[one][1] <= 199, "guest walks toward council")
        a.command("MOVE 0 0")
        pulse(12)
        verify(host.state.avatars[one][1] - start_x >= 14 and host.state.avatars[0][1:3] == home,
               "guest input moved its avatar only")

        b = spawn("join", port)
        until(lambda: all_ready(3), "second guest joins")
        two = b.state.slot
        verify(two != one and two != 0, "distinct slot for guest two")
        start_y = host.state.avatars[two][2]
        b.command("MOVE 0 1")
        until(lambda: host.state.avatars[two][2] >= start_y + 12, "second guest walks independently")
        b.command("MOVE 0 0")
        pulse(12)
        until(lambda: all(p.state.avatars[two][2] == host.state.avatars[two][2] for p in peers),
              "observers agree on the second guest's stationary position")
        verify(host.state.avatars[0][1:3] == home, "host has not moved")

        # Host is not near the council; the first guest is. The authority must
        # use that guest's position, not the host's, for journal and chest actions.
        a.command("ACT choose 0 0")
        until(lambda: all((p.state.stage, p.state.allegiance) == (1, 1) for p in peers), "shared quest update")
        a.command("ACT item %d 5" % ord("t"))  # Take one brass gear from the local chest.
        until(lambda: all((p.state.gears, p.state.chest) == (1, 3) for p in peers), "shared chest / backpack")

        c = spawn("join", port)
        until(lambda: all_ready(4) and (c.state.stage, c.state.gears, c.state.chest) == (1, 1, 3),
              "late join gets full authoritative world and journal")
        verify(len(set(p.state.slot for p in peers)) == 4, "four distinct player slots")

        extra = spawn("join", port)
        until(lambda: not extra.state.active, "fifth player rejected")
        verify(not extra.state.ready and host.state.count == 4, "full party affected existing players")
        peers.remove(extra)
        extra.send("CLOSE")
        verify(extra.p.wait(timeout=3) == 0, "extra guest closes cleanly")

        c.command("ACT travel 4 0")  # Guests cannot move the whole party.
        pulse(20)
        verify(all(p.state.region == 0 for p in peers), "guest travel was rejected")
        host.command("ACT travel 4 0")
        until(lambda: all(p.state.region == 4 and p.state.stage == 1 and p.state.gears == 1 for p in peers),
              "host travel carries party to the Siphon without resetting progress")
        until(lambda: all(p.state.clock > 480 for p in peers), "shared campaign clock advanced")
        verify(max(p.state.clock for p in peers) - min(p.state.clock for p in peers) <= 1, "clocks diverged")

        # Abrupt process termination must free the slot and leave the party intact.
        peers.remove(b)
        b.p.kill()
        b.p.wait(timeout=3)
        until(lambda: all_ready(3) and not host.state.avatars[two][0], "dropped guest removed")
        replacement = spawn("join", port)
        until(lambda: all_ready(4) and replacement.state.region == 4 and replacement.state.stage == 1 and
              replacement.state.gears == 1, "rejoin gets current shared world")
        verify(replacement.state.slot == two, "released slot reused without stale identity")
        peers.remove(host)
        host.send("CLOSE")
        verify(host.p.wait(timeout=3) == 0, "host graceful close")
        until(lambda: all(not p.state.active and not p.state.ready for p in peers), "guests observe host exit")

    print("PASS TCP loopback: 4 separate players, movement, proximity-checked quest/chest, late join, "
          "pack/full-party rejection, host-only travel, shared clock, disconnect/rejoin and host exit", flush=True)


if __name__ == "__main__":
    if len(sys.argv) != 3:
        raise SystemExit(__doc__)
    run(str(pathlib.Path(sys.argv[1]).resolve()), str(pathlib.Path(sys.argv[2]).resolve()))
