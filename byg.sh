#!/bin/bash
cd `dirname $0`
echo "Bygger server"
g++ -g -o server server.cpp `sdl-config --cflags --libs` -lSDL_net
echo "Bygger kode"
g++ -g -o kode kode.cpp `sdl-config --cflags --libs` -lSDL_net
echo "Færdig"
exec bash
