"""Only compile panel and bus drivers used on the 1.75C.

The bundled GFX library includes unrelated parallel LCD drivers that target
older ESP-IDF GPIO types. Keep the vendor libraries unchanged.
"""
Import("env")


def select_gfx(node):
    return node if node.name in {
        "Arduino_DataBus.cpp", "Arduino_G.cpp", "Arduino_GFX.cpp",
        "Arduino_TFT.cpp", "Arduino_OLED.cpp", "Arduino_Canvas.cpp",
        "Arduino_ESP32QSPI.cpp", "Arduino_CO5300.cpp",
    } else None


env.AddBuildMiddleware(select_gfx, "*GFX_Library_for_Arduino/src/*.cpp")
