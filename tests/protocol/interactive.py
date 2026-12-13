"""Check one live protocol session. CTest supplies the outer timeout."""

import re
import subprocess
import sys
from pathlib import Path


def check_session(engine: str, size: int) -> None:
    with subprocess.Popen(
        [engine],
        stdin=subprocess.PIPE,
        stdout=subprocess.PIPE,
        text=True,
        encoding="ascii",
    ) as process:
        assert process.stdin and process.stdout

        def send(*commands: str) -> None:
            process.stdin.write("\n".join(commands) + "\n")
            process.stdin.flush()

        def expect(pattern: str) -> None:
            while True:
                line = process.stdout.readline()
                if not line:
                    raise RuntimeError(f"Unexpected EOF while waiting for {pattern!r}")
                text = line.strip()
                if re.fullmatch(pattern, text):
                    return
                if not text.startswith("MESSAGE "):
                    raise AssertionError(f"Expected {pattern!r}, got {text!r}")

        try:
            center = f"{size // 2},{size // 2}"
            expect(r"MESSAGE PentaZen .* by Sun Yuliang")
            send("ABOUT")
            expect(
                r'name="PentaZen", version=".*", author="Sun Yuliang", country="China"'
            )
            send("START 19", f"start {size}", "INFO hash_size 1024")
            expect("ERROR unsupported size")
            expect("OK")
            send("INFO folder a path with spaces", "BEGIN")
            expect(center)
            send(f"TURN {center}", "TAKEBACK 0,0", f"TAKEBACK {center}", "TAKEBACK")
            expect("ERROR invalid move")
            expect("ERROR invalid takeback")
            expect("OK")
            expect("ERROR invalid takeback")
            send("TURN -1,7", "TURN 6,33", "TURN 7;7", "TURN 1,1 junk")
            for _ in range(4):
                expect("ERROR invalid move")
            send("INFO thread_num 0", "INFO hash_size 0", "INFO rule 9")
            expect("ERROR invalid thread count")
            expect("ERROR invalid hash size")
            expect("ERROR unsupported rule")
            send("YXBOARD", "0,0,1", "1,1,2", "DONE", "INFO thread_num 2")
            send("BOARD", "0,0,1", "0,0,2", "2,2,1", "DONE", "TAKEBACK 1,1")
            expect("ERROR invalid board")
            expect("OK")
            send("BOARD", "5,5,3", "DONE", "RESTART")
            expect("ERROR invalid board")
            expect("OK")
            if size == 15:
                send("INFO rule 4", "YXSHOWFORBID")
                expect(r"FORBID \.")
                send("SWAP2BOARD", "7,7", "6,8", "DONE")
                expect("ERROR invalid board")
                send("SWAP2BOARD", "DONE")
                expect("7,7 6,8 9,5")
                send("INFO timeout_turn 75", "SWAP2BOARD", "7,7", "6,8", "9,5", "DONE")
                expect(r"SWAP|\d+,\d+")
                # Replay a real terminal tactic, grouping stones by owner.
                moves = (
                    (Path(__file__).parents[1] / "fixtures/pen_slo.txt")
                    .read_text()
                    .split()
                )
                board = [
                    f"{ord(m[0]) - ord('a')},{int(m[1:]) - 1},{2 - i % 2}"
                    for i, m in enumerate(moves[:-1])
                ]
                send("BOARD", *board[1::2], *board[::2], "DONE")
                expect("6,7")
                send("BEGIN")
                expect("ERROR game already over")
            else:
                send("INFO rule 1", "SWAP2BOARD", "DONE")
                expect("ERROR unsupported rule")
                expect("ERROR invalid board")
            send("RESTART", "INFO timeout_turn 120", "TURN 7,7")
            expect("OK")
            expect(r"MESSAGE dep [0-9]+-[0-9]+ ev .*")
            expect(r"\d+,\d+")
            send("END")
            if process.wait(timeout=5):
                raise RuntimeError("Engine exited unsuccessfully")
        finally:
            if process.poll() is None:
                process.kill()


if __name__ == "__main__":
    path, side = sys.argv[1:]
    check_session(path, int(side))
    # An interrupted payload must exit on EOF without spinning on stale input.
    result = subprocess.run(
        [path],
        input="BOARD\n7,7,1\n",
        capture_output=True,
        text=True,
        timeout=5,
        check=True,
    )
    if "ERROR invalid board" not in result.stdout:
        raise AssertionError(result.stdout)
