from ai_match import ai_match
from concurrent.futures import ThreadPoolExecutor
from threading import Lock
from time import sleep
from utility import *
import Queue
import prettytable

MaxWorkers = 14
AIPath = "C:/Users/sunyu/gomoku/PentaZen-Cpp/test/exe/pbrain-"

# AI list, with AI name, timeout_turn, target/benchmark info
AIs = [
    ["PentaZen", 100, "t"],
    ["embryo20_f", 100, "b"],
    # ["rapfi19", 100, "b"],
    # ["SlowRenju_x64", 100, "b"],
    # ["Tito2014", 100, "b"],
    # ["whose20190401x64", 100, "b"],
    # ["Wine18", 100, "b"],
    # ["Yixin2018", 100, "b"],
]

StatDict = dict()
ScoreDict = dict()
RunningWorkers = Atomic(0)
Mutex = Lock()


# Settings of one game
class Setting:
    def __init__(self, opening, opening_num, cmd_1, cmd_2, timeout_turn_1, timeout_turn_2):
        self.opening = opening
        self.opening_num = opening_num
        self.cmd_1 = cmd_1
        self.cmd_2 = cmd_2
        self.timeout_turn_1 = timeout_turn_1
        self.timeout_turn_2 = timeout_turn_2

    def show_info(self):
        print "opening", self.opening_num, self.opening
        print self.cmd_1, self.timeout_turn_1, "vs", self.cmd_2, self.timeout_turn_2


# Run one game
def run_game(setting):
    ai_1 = setting.cmd_1
    ai_2 = setting.cmd_2

    game = ai_match(board_size=15,
                    opening=str_to_pos(setting.opening),
                    cmd_1=AIPath + ai_1 + ".exe",
                    cmd_2=AIPath + ai_2 + ".exe",
                    protocol_1="new",
                    protocol_2="new",
                    timeout_turn_1=setting.timeout_turn_1,
                    timeout_turn_2=setting.timeout_turn_2,
                    timeout_match_1=86400000,
                    timeout_match_2=86400000,
                    max_memory_1=350 * 1024 * 1024,
                    max_memory_2=350 * 1024 * 1024,
                    game_type=1,
                    rule=0,
                    folder_1="C:/Users/sunyu/gomoku/piskvork/output/",
                    folder_2="C:/Users/sunyu/gomoku/piskvork/output/",
                    working_dir_1="C:/Users/sunyu/gomoku/piskvork/exe/",
                    working_dir_2="C:/Users/sunyu/gomoku/piskvork/exe/",
                    tolerance=1000)

    msg, psq, result, endby = game.play()

    result_info = ""
    endby_info = ""

    if result == 0:
        result_info = "draw"
        StatDict[ai_1]["win"] += 0.5
        StatDict[ai_1]["lose"] += 0.5
        StatDict[ai_2]["win"] += 0.5
        StatDict[ai_2]["lose"] += 0.5
        ScoreDict[ai_2][ai_1] += 0.5
        ScoreDict[ai_1][ai_2] += 0.5
    elif result == 1:
        result_info = ai_2 + " wins"
        StatDict[ai_2]["win"] += 1.0
        StatDict[ai_1]["lose"] += 1.0
        ScoreDict[ai_2][ai_1] += 1.0
    elif result == 2:
        result_info = ai_1 + " wins"
        StatDict[ai_1]["win"] += 1.0
        StatDict[ai_2]["lose"] += 1.0
        ScoreDict[ai_1][ai_2] += 1.0

    if endby == 0:
        endby_info = "draw/five"
    elif endby == 1:
        endby_info = "foul"
    elif endby == 2:
        endby_info = "timeout"
    elif endby == 3:
        endby_info = "illegal coordinate"
    elif endby == 4:
        endby_info = "crash"

    with Mutex:
        print "================================================================================"
        setting.show_info()
        # print msg
        print "result", result_info, "endby", endby_info

    RunningWorkers.dec(1)


# Output the whole match info
def print_result():
    # Sort AIs according to descending win games
    sorted_ais = []
    win_dict = dict()

    for i in StatDict.items():
        win_dict[i[0]] = i[1]["win"]

    for i in sorted(win_dict.items(), key=lambda kv: (kv[1], kv[0]), reverse=True):
        sorted_ais.append(i[0])

    # Construct a table with match info
    x = prettytable.PrettyTable(align="c", hrules=prettytable.ALL, padding_width=1)
    first_row = [""]

    for ai in sorted_ais:
        name = ai[0:3] + "." + ai[-2:]
        first_row.append(name.upper())
    first_row.append("WIN")
    first_row.append("LOSE")
    x.field_names = first_row

    for ai_1 in sorted_ais:
        row = []
        name = ai_1
        row.append(name.upper())
        for ai_2 in sorted_ais:
            if ai_1 == ai_2:
                score = ""
            else:
                score = str(ScoreDict[ai_1][ai_2]) + ":" + str(ScoreDict[ai_2][ai_1])
            row.append(score)
        row.append(StatDict[ai_1]["win"])
        row.append(StatDict[ai_1]["lose"])
        x.add_row(row)

    print "================================================================================"
    print x


class BoundThreadPoolExecutor(ThreadPoolExecutor):
    def __init__(self, *args, **kwargs):
        super(BoundThreadPoolExecutor, self).__init__(*args, **kwargs)
        self._work_queue = Queue.Queue(maxsize=0)


if __name__ == '__main__':
    openings = read_opening("C:/Users/sunyu/gomoku/PentaZen-Cpp/test/openings.txt", 15)
    settings = []
    opening_num = 0

    # Initialize global dictionaries
    for ai in AIs:
        dict_2d_update(StatDict, ai[0], "win", 0.0)
        dict_2d_update(StatDict, ai[0], "lose", 0.0)
    for ai_1 in AIs:
        for ai_2 in AIs:
            dict_2d_update(ScoreDict, ai_1[0], ai_2[0], 0.0)
            dict_2d_update(ScoreDict, ai_2[0], ai_1[0], 0.0)

    # Generate all games
    for opening in openings:
        for ai_1 in AIs:
            for ai_2 in AIs:
                if not ai_1[0] == ai_2[0] and ai_1[2] == "t":
                    settings.append(Setting(opening, opening_num, ai_1[0], ai_2[0], ai_1[1], ai_2[1]))
                    settings.append(Setting(opening, opening_num, ai_2[0], ai_1[0], ai_2[1], ai_1[1]))
        opening_num = opening_num + 1

    # Start all games
    with BoundThreadPoolExecutor(max_workers=MaxWorkers) as executor:
        for setting in settings:
            future = executor.submit(run_game, setting)

    print_result()
