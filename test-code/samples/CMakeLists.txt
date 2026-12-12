# Samples from apps/samples of SGI Open Inventor.
executable(spaceball SOURCES spaceball.cpp LIBS SoFl)

# SoFlWalkViewer with the spaceball (SoFlSpacenavDevice is still a no-op).
# Usage: spballViewer [file.iv] (default: parkbench.iv, run from test-code/data)
executable(spballViewer SOURCES spballViewer.cpp LIBS SoFl)
