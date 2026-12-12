executable(trims SOURCES trims.cpp LIBS SoFl)

executable(fullviewer SOURCES fullviewer.cpp LIBS SoFl)

executable(examinerviewer SOURCES examinerviewer.cpp LIBS SoFl)

executable(examinerviewer_with_callback SOURCES examinerviewer_with_callback.cpp LIBS SoFl)

executable(planeviewer SOURCES planeviewer.cpp LIBS SoFl)

executable(embeddedexaminer SOURCES embeddedexaminer.cpp LIBS SoFl)

executable(allviewer SOURCES allviewer.cpp LIBS SoFl)

executable(background_canvas SOURCES background_canvas.cpp LIBS SoFl OpenGL::GL)


executable(walkviewer SOURCES walkviewer.cpp LIBS SoFl)

# A full viewer that is not built, next to a small window
executable(decorationwidgets SOURCES decorationwidgets.cpp LIBS SoFl)
