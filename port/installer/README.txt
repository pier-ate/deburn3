deburn3: Burnout 3: Takedown for Windows
========================================

You need your own copy of the game: a disc image (.iso) of the USA or European version for the original
Xbox.
It is not included.

- If you used the installer and chose your .iso there, just start deburn3.
  If you move the .iso later, run the installer again and choose it there.
- Otherwise put the .iso next to deburn3.exe, or write its full path into a text file disc.txt next to it.

Your files are in the folder "Saved Games\deburn3" of your user folder, or, with the zip, next to deburn3.exe
(portable.txt there says so):

  saves\         your save games. Copy this folder to keep a backup.
  deburn3.ini    the settings (in the game: PC SETTINGS in the main menu)
  deburn3.log    what the last run did: look here, or send it along, if something goes wrong
                 (it names folders of your PC). After a crash, deburn3 offers to report it on GitHub.

Uninstalling deburn3 leaves them where they are.

The game needs Windows 10 (version 1903) or later, 64-bit, and a graphics card with Vulkan 1.3 or Direct3D 11.
It uses Vulkan where that starts. To ask for Direct3D 11, start it with: deburn3.exe --renderer d3d11

Licences
--------

deburn3 uses the libraries below. Their licences are in the folder licenses\.

  SDL                         zlib licence
  FFmpeg                      LGPL 2.1 or later, in b3wma.dll and b3xmv.dll
  libjuice                    MPL 2.0, in juice.dll
  DirectX Shader Compiler     LLVM / MIT / Microsoft licences, dxc32\dxcompiler.dll
  volk, Vulkan headers        MIT / Apache 2.0

licenses\SOURCES.txt says which versions they are and where their source code is. You may replace the DLLs of FFmpeg and
libjuice with your own builds.
