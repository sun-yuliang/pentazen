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

#include <algorithm>
#include <iostream>
#include <string>

namespace {

void toUpper(std::string& str) {
  std::transform(str.begin(), str.end(), str.begin(), ::toupper);
}

}  // namespace

void loop() {
  std::string cmd;

  while(true) {
    std::cin >> cmd;
    toUpper(cmd);

    if(cmd == "D") {
    } else if(cmd == "U") {
    } else if(cmd == "P") {
    }
  }
}
