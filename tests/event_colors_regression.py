#!/usr/bin/env python3
"""Check that event and nickname colors stay distinct from message colors."""

from pathlib import Path
import re
import socket
import subprocess
import sys
import tempfile


def exercise(binary, directory):
    (directory / "hexchat.conf").write_text(
        "text_color_nicks = 1\ntext_replay = 1\nirc_logging = 1\nnet_throttle = 0\n"
    )
    (directory / "colors.conf").write_text("color_18 = ffff 0000 ffff\n")
    with socket.create_server(("127.0.0.1", 0)) as listener:
        listener.settimeout(15)
        port = listener.getsockname()[1]
        proc = subprocess.Popen(
            [binary, "-d", str(directory), "-n", "-a", f"irc://127.0.0.1:-{port}"]
        )
        try:
            conn, _ = listener.accept()
            conn.settimeout(10)
            with conn, conn.makefile("rb") as stream:
                conn.sendall(
                    b":srv 001 Tester :welcome\r\n"
                    b":Tester!me@host JOIN :#room\r\n"
                    b":Alice!a@host PRIVMSG #room :\x0318,31sample\x0399,99\r\n"
                    b"PING :done\r\n"
                )
                for line in stream:
                    if line.startswith(b"PONG") and b"done" in line:
                        break
                else:
                    raise AssertionError("client disconnected before the final PONG")

            history = next(directory.glob("scrollback/*/#room.txt")).read_bytes()
            assert b"\x0518" in history, history
            assert re.search(rb"\x05[0-9]{2}Alice", history), history
            assert b"\x0318,31sample\x0399,99" in history, history
            logs = b"".join(p.read_bytes() for p in directory.rglob("*.log"))
            assert b"sample" in logs and b"\x05" not in logs, logs
        finally:
            proc.terminate()
            proc.wait(timeout=5)


if __name__ == "__main__":
    with tempfile.TemporaryDirectory() as tmp:
        exercise(sys.argv[1], Path(tmp))
