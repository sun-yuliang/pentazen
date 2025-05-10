/*      _____                __    ______
 *     / ___ \              / /   /___  /
 *    / /__/ /___  ____  __/ /_______/ /    ____  ____
 *   / _____/ __ \/ __ \/_   _/ __  / /    / __ \/ __ \
 *  / /    /  ___/ / / / / /_/ /_/ / /____/  ___/ / / /
 * /_/     \____/_/ /_/ /___/\__,_/______/\____/_/ /_/
 *
 * PentaZen, a Gomoku/Renju playing engine developed by Sun Yuliang.
 */

#include "protocol.h"

#include <sstream>

#include "thread.h"
#include "tt.h"

namespace {

  void to_upper(std::string& str) {
    for(auto& c: str) {
      if(std::isalpha(c)) {
        c = std::toupper(c);
      }
    }
  }

}  // namespace

// Main protocol loop for handling commands from the GUI.
void protocol_loop() {
  std::string cmd, sub_cmd;
  Move move;
  int num, rank, file;
  char comma;

  // Generate necessary tables for searching
  search_init();

  // Initialize thread pool with default thread count
  Threads.set(1);

  // Initialize transposition table with default size
  TT.resize(TT_SIZE);

  // Print engine information
  sync_cout << engine_info() << sync_endl;

  // Main command processing loop
  while(true) {
  next_command:
    // Read and process the next command
    std::cin >> cmd;
    to_upper(cmd);

    // Terminate all active search threads before processing new command
    Threads.terminate = true;
    for(auto& thread: Threads) {
      thread->wait_for_search_finished();
    }

    // Process the command
    if(cmd == "ABOUT") {
      // Return engine information
      sync_cout << "name=\"" << ENGINE_NAME << "\", version=\"" << ENGINE_VERSION << "\", author=\"" << ENGINE_AUTHOR
                << "\", country=\"China\"" << sync_endl;

    } else if(cmd == "BEGIN") {
      // Start thinking and make the first move
      Threads.think_and_move();

    } else if(cmd == "BOARD" || cmd == "YXBOARD") {
      // Process board setup commands
      std::cin >> sub_cmd;
      to_upper(sub_cmd);

      while(sub_cmd != "DONE") {
        std::stringstream ss(sub_cmd);
        if(!(ss >> rank >> comma >> file >> comma >> num)) {
          sync_cout << "ERROR invalid move format" << sync_endl;
          goto next_command;
        }

        if(!is_ok(move = make_move(rank, file))) {
          sync_cout << "ERROR invalid move coordinates" << sync_endl;
          goto next_command;
        }

        Threads.do_move(move);
        std::cin >> sub_cmd;
        to_upper(sub_cmd);
      }

      // If it's a regular BOARD command, generate a move after setup
      if(cmd == "BOARD") {
        Threads.think_and_move();
      }

    } else if(cmd == "END") {
      // Exit the protocol loop
      break;

    } else if(cmd == "INFO") {
      // Handle engine configuration parameters
      // No input range check. GUI should ensure that.
      std::cin >> sub_cmd;
      to_upper(sub_cmd);

      if(sub_cmd == "RULE") {
        std::cin >> num;
        Threads.set_rule(Rule(num));

      } else if(sub_cmd == "HASH_SIZE") {
        size_t kb;
        std::cin >> kb;
        TT.resize(kb / 1024);

      } else if(sub_cmd == "THREAD_NUM") {
        std::cin >> num;
        Threads.set(num);

      } else if(sub_cmd == "TIME_LEFT") {
        std::cin >> Threads.timeLeft;

      } else if(sub_cmd == "TIMEOUT_MATCH") {
        std::cin >> Threads.timeoutMatch;

      } else if(sub_cmd == "TIMEOUT_TURN") {
        std::cin >> Threads.timeoutTurn;
      }

    } else if(cmd == "RECTSTART") {
      // Unsupported board size command
      sync_cout << "ERROR unsupported size" << sync_endl;

    } else if(cmd == "RESTART") {
      // Reset the game state
      Threads.reset();
      sync_cout << "OK" << sync_endl;

    } else if(cmd == "START") {
      // Initialize a new game with specified board size
      std::cin >> num;
      if(num != BOARD_SIDE) {
        sync_cout << "ERROR unsupported size" << sync_endl;
        goto next_command;
      }
      Threads.reset();
      sync_cout << "OK" << sync_endl;

    } else if(cmd == "TAKEBACK") {
      // Undo the last move
      Threads.undo_move();
      sync_cout << "OK" << sync_endl;

    } else if(cmd == "TURN") {
      // Process opponent's move and generate response
      std::cin >> rank >> comma >> file;
      if(!is_ok(move = make_move(rank, file))) {
        sync_cout << "ERROR invalid move" << sync_endl;
        goto next_command;
      }
      Threads.do_move(move);
      Threads.think_and_move();

    } else if(cmd == "YXSTOP") {
      // Stop thinking

    } else if(cmd == "YXHASHCLEAR") {
      // Clear the transposition table and history heuristics
      TT.clear();
      Threads.clear_history();

    } else if(cmd == "YXSHOWFORBID") {
      // Show forbidden moves in Renju rule
      if(Threads.rule == RENJU) {
        sync_cout_start();
        std::cout << "FORBID ";
        for(auto m = Move(0); m != MOVE_CAPACITY; ++m) {
          if(Threads.is_empty(m) && Threads.is_foul(m)) {
            std::cout << (rank_of(m) < 10 ? "0" : "") << rank_of(m) << (file_of(m) < 10 ? "0" : "") << file_of(m);
          }
        }
        std::cout << ".\n";
        sync_cout_end();
      }

    } else if(cmd == "YXSHOWINFO") {
      // Show engine resource capabilities
      Threads.yxprotocol = true;
      sync_cout << "MESSAGE INFO MAX_HASH_SIZE 24\n"
                << "MESSAGE INFO MAX_THREAD_NUM 32" << sync_endl;

    } else {
      // Unknown command
      // sync_cout << "ERROR unknown command " << cmd << sync_endl;
    }
  }
}
