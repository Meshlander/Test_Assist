@echo off
cls

echo Copyright (C) [September 7, 2014] [Gergely Zara] - All Rights Reserved

echo - (WIN32) Reading Win32 [SERVER] resource file.
rc server_rec_file.rc

echo - (WIN32) Compiling [SERVER] using Win32 MSVC.
cl -MT -GR- -EHa- -Oi -W4 -O2 /Fe: LA_SERVER.exe LA_SERVER.cpp server_rec_file.res /link -opt:ref user32.lib gdi32.lib winmm.lib Ws2_32.lib Opengl32.lib wsock32.lib

echo - (WIN32) Reading Win32 [CLIENT] resource file.
rc client_rec_file.rc

echo - (WIN32) Compiling [CLIENT] using Win32 MSVC.
cl -MT -GR- -EHa- -Oi -W4 -O2 /Fe: LA_CLIENT.exe LA_CLIENT.cpp client_rec_file.res /link -opt:ref user32.lib gdi32.lib winmm.lib Ws2_32.lib Opengl32.lib wsock32.lib