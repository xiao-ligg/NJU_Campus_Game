set(MAINWINDOW_SRC
    ${CMAKE_CURRENT_SOURCE_DIR}/mainwindow.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/mainwindow.h
    ${CMAKE_CURRENT_SOURCE_DIR}/mainwindow.ui
    ${CMAKE_CURRENT_SOURCE_DIR}/playerstatswindow.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/playerstatswindow.h
    ${CMAKE_CURRENT_SOURCE_DIR}/eventdialogoverlay.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/eventdialogoverlay.h
    ${CMAKE_CURRENT_SOURCE_DIR}/worldmapoverlay.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/worldmapoverlay.h
    ${CMAKE_CURRENT_SOURCE_DIR}/teleportconfirmdialog.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/teleportconfirmdialog.h
    ${CMAKE_CURRENT_SOURCE_DIR}/mainmenuoverlay.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/mainmenuoverlay.h
    ${CMAKE_CURRENT_SOURCE_DIR}/playerselectoverlay.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/playerselectoverlay.h
    ${CMAKE_CURRENT_SOURCE_DIR}/tutorialoverlay.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/tutorialoverlay.h
    ${CMAKE_CURRENT_SOURCE_DIR}/endingoverlay.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/endingoverlay.h
    ${CMAKE_CURRENT_SOURCE_DIR}/settingsbutton.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/settingsbutton.h
    ${CMAKE_CURRENT_SOURCE_DIR}/attributechangebubble.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/attributechangebubble.h
)

target_sources(${PROJECT_NAME} PRIVATE ${MAINWINDOW_SRC})
