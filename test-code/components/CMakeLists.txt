executable(coloreditor SOURCES coloreditor.cpp LIBS SoFl)

executable(coloreditor_embedded SOURCES coloreditor_embedded.cpp LIBS SoFl)

executable(materialeditor SOURCES materialeditor.cpp LIBS SoFl)

executable(materialeditor_embedded SOURCES materialeditor_embedded.cpp LIBS SoFl)

# light, material and transform slider sets on the nodes of a scene
executable(slidersets SOURCES slidersets.cpp LIBS SoFl)

# Usage: materiallist [dir] (dir contains materials/<palette>/<file>)
executable(materiallist SOURCES materiallist.cpp LIBS SoFl)

# Usage: grapheditor_viewer [file.iv]
executable(grapheditor_viewer SOURCES grapheditor_viewer.cpp LIBS SoFl)

executable(renderarea SOURCES renderarea.cpp LIBS SoFl)

executable(scrollview SOURCES scrollview.cpp LIBS SoFl)

executable(tripleview SOURCES tripleview.cpp LIBS SoFl WINDOWS)

executable(decoration SOURCES decoration.cpp LIBS SoFl)

executable(clipboard SOURCES clipboard.cpp LIBS SoFl)

executable(printdialog SOURCES printdialog.cpp LIBS SoFl)

executable(graphed SOURCES graphed.cpp LIBS SoFl)

executable(clipboardsync SOURCES clipboardsync.cpp LIBS SoFl)
