executable(crash
        SOURCES crash.cpp
        LIBS SoFl)

executable(teardown-asan
        SOURCES teardown_asan.cpp
        LIBS SoFl)

executable(glshot
        SOURCES glshot.cpp
        LIBS SoFl)
