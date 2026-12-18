@echo off
gcc main.c mongoose.c -o events -lws2_32
events.exe
