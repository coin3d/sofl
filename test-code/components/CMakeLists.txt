executable(coloreditor SOURCES coloreditor.cpp LIBS SoFl)

executable(materialeditor SOURCES materialeditor.cpp LIBS SoFl)

executable(renderarea SOURCES renderarea.cpp LIBS SoFl)

executable(scrollview SOURCES scrollview.cpp LIBS SoFl)

executable(tripleview SOURCES tripleview.cpp LIBS SoFl)

executable(decoration SOURCES decoration.cpp LIBS SoFl)

# graphed.cpp needs SoFlGraphEditor, which SoFl does not provide yet
# (backlog B.01 in PIANO_REVIEW_SRC.txt).
