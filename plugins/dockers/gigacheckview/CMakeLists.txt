# Giga Sketch: Check View panel (flipped / grayscale preview of the whole image)
set(KRITA_GIGACHECKVIEW_SOURCES
    GigaCheckViewPlugin.cpp
    GigaCheckView.cpp)

kis_add_library(kritagigacheckview MODULE ${KRITA_GIGACHECKVIEW_SOURCES})
target_link_libraries(kritagigacheckview kritaui)
install(TARGETS kritagigacheckview DESTINATION ${KRITA_PLUGIN_INSTALL_DIR})
