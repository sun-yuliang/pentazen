"""Exercise the real Gomocup pipes and flushing. CTest supplies the outer timeout."""

import re
import subprocess
import sys
from pathlib import Path
from typing import TextIO


class Session:
    def __init__(self, writer: TextIO, reader: TextIO) -> None:
        self.writer = writer
        self.reader = reader

    def send(self, *commands: str) -> None:
        self.writer.write("\n".join(commands) + "\n")
        self.writer.flush()

    def expect(self, pattern: str) -> None:
        while True:
            line = self.reader.readline()
            if not line:
                raise RuntimeError(f"Unexpected EOF while waiting for {pattern!r}")
            text = line.strip()
            if re.fullmatch(pattern, text):
                return
            if not text.startswith("MESSAGE "):
                raise AssertionError(f"Expected {pattern!r}, got {text!r}")


def check_commands(session: Session, size: int) -> None:
    center = f"{size // 2},{size // 2}"
    session.expect(r"MESSAGE PentaZen .* by Sun Yuliang")
    session.send("ABOUT")
    session.expect(
        r'name="PentaZen", version=".*", author="Sun Yuliang", country="China"'
    )
    session.send("START 19", f"start {size}", "INFO hash_size 1024")
    session.expect("ERROR unsupported size")
    session.expect("OK")
    session.send("INFO folder a path with spaces", "BEGIN")
    session.expect(center)
    session.send(f"TURN {center}", "TAKEBACK 0,0", f"TAKEBACK {center}", "TAKEBACK")
    session.expect("ERROR invalid move")
    session.expect("ERROR invalid takeback")
    session.expect("OK")
    session.expect("ERROR invalid takeback")

    for move in ("-1,7", "6,33", "7;7", "1,1 junk", "2147483648,2"):
        session.send(f"TURN {move}")
        session.expect("ERROR invalid move")
    for setting, error in (
        ("thread_num 0", "invalid thread count"),
        ("thread_num 33", "invalid thread count"),
        ("hash_size 0", "invalid hash size"),
        ("rule 9", "unsupported rule"),
        ("time_left -1", "invalid INFO value"),
        ("timeout_turn 1 junk", "invalid INFO value"),
    ):
        session.send(f"INFO {setting}")
        session.expect(f"ERROR {error}")


def check_board_rejection(session: Session) -> None:
    session.send("YXBOARD", "0,0,1", "1,1,2", "DONE", "INFO thread_num 2")
    # Each rejected payload must be fully consumed and preserve the old board.
    for payload in (
        ("0,0,1", "0,0,2", "2,2,1", "DONE"),
        ("5,5,3", "DONE"),
        ("5,5,1", "DONE"),
        ("0,0,2", "1,1,2", "DONE"),
        ("99,0,1", "BEGIN", "done"),
        ("0,0,2", "DONE extra"),
    ):
        session.send("BOARD", *payload)
        session.expect("ERROR invalid board")
    session.send("TAKEBACK 1,1", "TAKEBACK 0,0", "RESTART")
    for _ in range(3):
        session.expect("OK")


def check_renju_and_swap(session: Session) -> None:
    session.send("INFO rule 4", "YXSHOWFORBID")
    session.expect(r"FORBID \.")
    session.send(
        "YXBOARD",
        "6,7,1",
        "8,7,1",
        "7,6,1",
        "7,8,1",
        "0,0,2",
        "0,1,2",
        "0,2,2",
        "0,3,2",
        "DONE",
        "YXSHOWFORBID",
        "TAKEBACK 0,3",
    )
    session.expect(r"FORBID 0707\.")
    session.expect("OK")
    session.send("SWAP2BOARD", "7,7", "6,8", "DONE")
    session.expect("ERROR invalid board")
    session.send("SWAP2BOARD", "DONE")
    session.expect("7,7 6,8 9,5")
    session.send("INFO timeout_turn 75")
    for extra in ((), ("7,8", "8,8")):
        session.send("SWAP2BOARD", "7,7", "6,8", "9,5", *extra, "DONE")
        session.expect(r"SWAP|\d+,\d+")


def check_tournament_position(session: Session) -> None:
    # Replay a real terminal tactic with the input grouped by owner.
    record = Path(__file__).parents[1] / "fixtures/pen_slo.txt"
    moves = record.read_text(encoding="ascii").split()
    board = [
        f"{ord(m[0]) - ord('a')},{int(m[1:]) - 1},{2 - i % 2}"
        for i, m in enumerate(moves[:-1])
    ]
    session.send("BOARD", *board[1::2], *board[::2], "DONE")
    session.expect("6,7")
    session.send("BEGIN")
    session.expect("ERROR game already over")


def check_session(engine: str, size: int) -> None:
    with subprocess.Popen(
        [engine],
        stdin=subprocess.PIPE,
        stdout=subprocess.PIPE,
        text=True,
        encoding="ascii",
    ) as process:
        assert process.stdin and process.stdout
        session = Session(process.stdin, process.stdout)
        try:
            check_commands(session, size)
            check_board_rejection(session)
            if size == 15:
                check_renju_and_swap(session)
                check_tournament_position(session)
            else:
                session.send("INFO rule 1", "SWAP2BOARD", "DONE")
                session.expect("ERROR unsupported rule")
                session.expect("ERROR invalid board")
            session.send("RESTART", "INFO timeout_turn 120", "TURN 7,7")
            session.expect("OK")
            session.expect(r"MESSAGE dep [0-9]+-[0-9]+ ev .*")
            session.expect(r"\d+,\d+")
            session.send("END")
            if process.wait(timeout=5):
                raise RuntimeError("Engine exited unsuccessfully")
        finally:
            if process.poll() is None:
                process.kill()


def check_interrupted_payload(engine: str) -> None:
    result = subprocess.run(
        [engine],
        input="BOARD\n7,7,1\n",
        capture_output=True,
        text=True,
        timeout=5,
        check=True,
    )
    if "ERROR invalid board" not in result.stdout:
        raise AssertionError(result.stdout)


if __name__ == "__main__":
    path, side = sys.argv[1:]
    check_session(path, int(side))
    check_interrupted_payload(path)
