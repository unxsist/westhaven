#!/usr/bin/env bash
# Builds the server for Linux: one file, build/samen-server. Needs nothing but a C++20 compiler.
set -euo pipefail
cd "$(dirname "$0")"; mkdir -p build
nice "${CXX:-c++}" -std=c++20 -O2 -Wall -Wextra -Wshadow -static-libstdc++ -static-libgcc samen-server.cpp ../../../Source/Eiland/IslandSamen.cpp ../../../Source/Eiland/IslandSamenRonde.cpp -o build/samen-server
nice "${CXX:-c++}" -std=c++20 -O2 -Wall -Wextra -Wshadow samen-kind.cpp ../../../Source/Eiland/IslandSamen.cpp ../../../Source/Eiland/IslandSamenRonde.cpp -o build/samen-kind      # children for tests
echo "build/samen-server"
