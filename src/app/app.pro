message("Entering app.pro")

TEMPLATE = subdirs
SUBDIRS = \
    seamlyme \
    seamly2d

macx{# For making app bundle seamlyme must exist before seamly2d.app will be created
    seamly2d.depends = seamlyme
}

# seamly2d.pro copies seamlyme.exe into the shared Windows Qt runtime, so seamlyme must link first.
win32{
    seamly2d.depends = seamlyme
}
