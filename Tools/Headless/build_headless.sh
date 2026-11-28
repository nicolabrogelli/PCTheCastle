#!/bin/sh
# THE CASTLE - harness di test senza Unreal (g++ o clang++)
set -e
cd "$(dirname "$0")"
CORE=../../Source/TheCastle/Private/Core
CXX=${CXX:-g++}
mkdir -p out
$CXX -std=c++17 -O2 -Wall -I../../../../data -o out/castle_headless HeadlessMain.cpp \
  $CORE/CastleHardware.cpp $CORE/CastlePsg.cpp $CORE/CastlePawn.cpp $CORE/CastleSupport.cpp \
  $CORE/CastleSeg3.cpp $CORE/CastleSeg4.cpp $CORE/CastleSeg7.cpp $CORE/CastleAudio.cpp \
  $CORE/CastleV9.cpp $CORE/CastleMain.cpp $CORE/CastleMachine.cpp -lpthread
./out/castle_headless out
