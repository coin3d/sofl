executable(coloreditor SOURCES coloreditor.cpp LIBS SoFl)

executable(materialeditor SOURCES materialeditor.cpp LIBS SoFl)

executable(renderarea SOURCES renderarea.cpp LIBS SoFl)

executable(scrollview SOURCES scrollview.cpp LIBS SoFl)

executable(tripleview SOURCES tripleview.cpp LIBS SoFl)

executable(decoration SOURCES decoration.cpp LIBS SoFl)

executable(clipboard SOURCES clipboard.cpp LIBS SoFl)

executable(printdialog SOURCES printdialog.cpp LIBS SoFl)

executable(graphed SOURCES graphed.cpp LIBS SoFl)

executable(clipboardsync SOURCES clipboardsync.cpp LIBS SoFl)

# slidersets.cpp needs SoFlLightSliderSet and friends: enabled when their
# example is written (the classes are provided by the library now).
