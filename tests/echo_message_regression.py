#!/usr/bin/env python3
"""Check sent messages before and after reconnecting without echo-message."""

import os
from pathlib import Path
import re
import signal
import socket
import subprocess
import sys
import tempfile


def serve(listener, echo):
    conn, _ = listener.accept()
    conn.settimeout(10)
    with conn, conn.makefile("rb") as stream:
        def send(line):
            conn.sendall(line + b"\r\n")

        requested = False
        sent = []
        for raw in stream:
            line = raw.rstrip(b"\r\n")
            if line.startswith(b"CAP LS"):
                send(b":srv CAP * LS :" + (b"echo-message" if echo else b""))
            elif line.startswith(b"CAP REQ"):
                assert line == b"CAP REQ :echo-message", line
                requested = True
                send(b":srv CAP Tester ACK :echo-message")
            elif line == b"CAP END":
                assert requested == echo
                send(b":srv 001 Tester :welcome")
                send(b":Tester!me@host JOIN :#room")
                send(b":srv 376 Tester :end of motd")
            elif line.startswith((b"PRIVMSG ", b"NOTICE ")):
                sent.append(line)
                if echo:
                    # Only the server's final version should be displayed.
                    send(b":Tester!me@host " + line.replace(b"channel-text", b"filtered-text"))
            elif line == b"PING :done":
                # Wait until the client has processed all preceding echoes.
                send(b"PING :finished")
            elif line.startswith(b"PONG") and b"finished" in line:
                break
        else:
            raise AssertionError("client disconnected before the final PONG")

    assert len(sent) == 9, sent
    assert b"".join(line.split(b" :", 1)[1] for line in sent[-2:]) == b"x" * 650


def check_logs(directory, connections):
    logs = {p.stem.lower(): p.read_bytes() for p in directory.glob("scrollback/*/*.txt")}
    assert "tester" not in logs, logs
    assert all(b"test-password" not in log for log in logs.values()), logs
    assert sum(log.count(b"identify ****") for log in logs.values()) == connections, logs
    assert logs["#room"].count(b"filtered-text") == 1, logs
    assert logs["#room"].count(b"channel-text") == connections - 1, logs
    assert sum(map(len, re.findall(b"x{2,}", logs["#room"]))) == 650 * connections, logs
    for target, words in {
        "#room": [b"notice-text"],
        "alice": [b"query-text", b"dialog-text", b"action-text", b"message-text"],
    }.items():
        for word in words:
            assert logs[target].count(word) == connections, logs
            assert sum(log.count(word) for log in logs.values()) == connections, logs


def exercise(binary, directory):
    with socket.create_server(("127.0.0.1", 0)) as listener:
        listener.settimeout(15)
        port = listener.getsockname()[1]
        (directory / "hexchat.conf").write_text(
            "gui_slist_skip = 1\ngui_tab_server = 0\nnet_throttle = 0\ntext_replay = 1\n"
            "net_auto_reconnect = 1\nnet_reconnect_delay = 1\n"
        )
        (directory / "servlist.conf").write_text(
            f"N=Test\nI=Tester\nF=8\nS=127.0.0.1/{port}\n"
            "C=doat #room say channel-text\n"
            "C=query Alice query-text\n"
            "C=doat Alice say dialog-text\n"
            "C=doat Alice me action-text\n"
            "C=msg Alice message-text\n"
            "C=doat Alice msg NickServ identify test-password\n"
            "C=doat #room notice #room notice-text\n"
            "C=doat #room say " + "x" * 650 + "\n"
            "C=quote PING :done\n"
        )
        proc = subprocess.Popen(
            ["xvfb-run", "-a", binary, "-d", str(directory), "-n"],
            start_new_session=True,
        )
        try:
            serve(listener, echo=True)
            check_logs(directory, 1)
            serve(listener, echo=False)
            check_logs(directory, 2)
        finally:
            if proc.poll() is None:
                os.killpg(proc.pid, signal.SIGTERM)
            proc.wait(timeout=5)


if __name__ == "__main__":
    with tempfile.TemporaryDirectory() as tmp:
        exercise(sys.argv[1], Path(tmp))
