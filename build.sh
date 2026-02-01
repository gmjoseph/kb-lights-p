#!/bin/bash
clear
rm -r build 
mkdir build

PATH=$PATH:/System/Library/Frameworks

clang -Wall -framework IOKit -framework CoreFoundation hardware_interface.c main.c -o build/main
./build/main
