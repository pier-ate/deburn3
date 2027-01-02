deburn3: Burnout 3: Takedown for Linux (experimental)
=====================================================

You need your own copy of the game: a disc image (.iso) of the USA or European version for the original
Xbox.
It is not included.

Put the .iso next to the program deburn3 in this folder, or write its full path into a text file disc.txt
next to it. Then start it:

  ./deburn3

This version is new: it has been tested with software graphics only, not with a real graphics card,
controller or Steam Deck. Please report how it goes, with the log:
https://github.com/pier-ate/deburn3/issues

Your files are in ~/.local/share/deburn3:

  saves/         your save games. Copy this folder to keep a backup.
  deburn3.ini    the settings (in the game: PC SETTINGS in the main menu)
  deburn3.log    what the last run did: look here, or send it along, if something goes wrong
                 (it names folders of your PC)

To keep them in this folder instead, put an empty file named portable.txt here before the first start.

The game needs a 64-bit PC with a processor with AVX (2011 or later), a graphics card with Vulkan 1.3, and
glibc 2.38 or later (Ubuntu 24.04, Debian 13, Fedora 39 or newer).

Licences
--------

deburn3 uses the libraries below. Their licences are in the folder licenses/.

  SDL                         zlib licence
  FFmpeg                      LGPL 2.1 or later, in libb3wma.so and libb3xmv.so
  libjuice                    MPL 2.0, in libjuice.so
  DirectX Shader Compiler     LLVM / Microsoft licences, libdxcompiler.so
  volk, Vulkan headers        MIT / Apache 2.0

licenses/SOURCES.txt says which versions they are and where their source code is. You may replace the libraries
of FFmpeg and libjuice with your own builds.
