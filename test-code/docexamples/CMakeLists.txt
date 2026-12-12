# The self-contained examples of the documentation (the \code blocks in the
# comments of the classes, without the license header), built to check that
# they compile. When one changes, change the comment too.

executable(doc_slider SOURCES slider.cpp LIBS SoFl)
executable(doc_lightsliderset SOURCES lightsliderset.cpp LIBS SoFl)
executable(doc_materialsliderset SOURCES materialsliderset.cpp LIBS SoFl)
executable(doc_transformsliderset SOURCES transformsliderset.cpp LIBS SoFl)
executable(doc_printdialog SOURCES printdialog.cpp LIBS SoFl)
# copy and paste without user interaction: exit status 0 if it worked, so
# it is also a test (test_code_doc_clipboard, see testsuite/CMakeLists.txt)
executable(doc_clipboard SOURCES clipboard.cpp LIBS SoFl)
executable(doc_walkviewer SOURCES walkviewer.cpp LIBS SoFl)
executable(doc_materialeditor SOURCES materialeditor.cpp LIBS SoFl)
