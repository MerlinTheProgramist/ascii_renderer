
CXX=g++
LIBS_LINKS=-lraylib -lavcodec -lavutil -lavfilter -lavformat -lswscale -lswresample
FLAGS=-std=c++23 -O3 -Wall -Wextra -Wpedantic $(LIBS_LINKS)

all: video_converter 3d_demo

video_converter: src/video_converter.cpp 
	@$(CXX) $(FLAGS)  -o $@ $^

3d_demo: src/3d_renderer.cpp
	@$(CXX) $(FLAGS) -o $@ $^
