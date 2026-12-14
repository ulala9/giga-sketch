# Giga Sketch: Drawing Timer panel
set(KRITA_GIGADRAWINGTIMER_SOURCES
    GigaDrawingTimerPlugin.cpp
    GigaDrawingTimerDock.cpp)

kis_add_library(kritagigadrawingtimer MODULE ${KRITA_GIGADRAWINGTIMER_SOURCES})
target_link_libraries(kritagigadrawingtimer kritaui)
install(TARGETS kritagigadrawingtimer DESTINATION ${KRITA_PLUGIN_INSTALL_DIR})
