#include <cassert>
#include <array>
#include <cstring>
#include <raylib.h>
#include <raymath.h>
#include <raylib-cpp.hpp>

#include "qualify.h"

const char CHARS[] = {' ', '.', ':', '-', '=', '+', '*', '#', '%', '@'};

char character_from_lightness(float lightness){
  const int index = std::floor(lightness * (sizeof(CHARS)-1));
  return CHARS[index];
}

enum AsciiationMode{
  SIMPLE_GRAYSCALE,
  CHARACTER_SHAPE,
};

constexpr AsciiationMode MODE = CHARACTER_SHAPE;
constexpr bool ANSI_COLOR = false;

constexpr float CELL_RATIO = 24.0f/14;
constexpr int CELL_W_RESOLUTION = 100;
constexpr int W=1920, H=1080;

constexpr int CELL_W=W/CELL_W_RESOLUTION;
constexpr int CELL_H=CELL_W*CELL_RATIO;
constexpr int CELLS_H=H/CELL_H, CELLS_W=W/CELL_W;

int main(){
  InitWindow(W, H, "image2ascii");
  SetTargetFPS(60);
  SetTraceLogLevel(LOG_WARNING);

  Camera3D cam{};
  cam.position = {5,1,5};
  cam.up = {0,1,0};
  cam.fovy = 45;
  cam.projection = CAMERA_PERSPECTIVE;

  RenderTexture2D rtex = LoadRenderTexture(W, H);
  Font font = LoadFont("FreeMono.otf");

  // initialize character map
  CharacterMap characterMap{};

  while(!WindowShouldClose()){

    UpdateCamera(&cam, CAMERA_ORBITAL);
    cam.target = {0,0,0};
    
    BeginTextureMode(rtex);
      ClearBackground(BLACK);

      BeginMode3D(cam);
          DrawCube({3,0.5,0}, 1.0f, 1.0f, 1.0f, RAYWHITE);
          DrawCubeWires({3,0.5,0}, 1,1,1, RED);

          DrawSphere({1,0.5,0}, 0.5f, RED);
          DrawCylinder({-1.5, 1, 0}, 0, 1, 1, 20, PINK);

          DrawCube({-1,0.5,0}, 1.0f, 1.0f, 1.0f, GREEN);
          DrawCubeWires({-1,0.5,0}, 1,1,1, RED);
          
          DrawGrid(10, 1.0f);
          
      EndMode3D();    
    EndTextureMode();

    // ascii processing
    raylib::Image im(rtex.texture);
    
    ImageFlipVertical(&im);
    // im.ColorGrayscale();
    // raylib::Image im_smol(im);
    // im_smol.Resize(CELLS_W, CELLS_H);

    
    constexpr size_t CHAR_SIZE = (ANSI_COLOR) ? sizeof("\e[38;2;255;255;255m_")-1 : 1;
    constexpr size_t LINE_SIZE = CHAR_SIZE*CELLS_W+1;

    std::array<char, CELLS_H*LINE_SIZE+1> cframe;

    for(int cy=0;cy<CELLS_H;++cy){
      const int y = CELL_H*cy;
      for(int cx=0;cx<CELLS_W;++cx){
        const int x = CELL_W*cx;

        char chr;
        switch(MODE){
          case SIMPLE_GRAYSCALE:{
            Vector4 avg_color{};
            for(int i=0;i<CELL_W;++i)
              for(int j=0;j<CELL_H;++j)
                avg_color += im.GetColor(x+i,H-1-(y+j)).Normalize();
            avg_color /= (CELL_W*CELL_H);

            float lum = rgba_to_luminance(avg_color.x, avg_color.y, avg_color.z, avg_color.w);
            chr = character_from_lightness(lum);
          }break;
          case CHARACTER_SHAPE:{
            cell_hash_t hash = im_qualify<3>(SubImage(im, {static_cast<float>(x), static_cast<float>(y)}, {CELL_W, CELL_H}));
            chr = characterMap.best_match(hash);
          }break;
        }

        // output character
        if(ANSI_COLOR){

          Color cell_color = im.GetColor(cx, cy);
          std::sprintf(&cframe[cy*LINE_SIZE + cx*CHAR_SIZE], "\e[38;2;%03i;%03i;%03im%c", cell_color.r, cell_color.g, cell_color.b, chr);
        }else{
          cframe[cy*(CELLS_W+1)+cx] = chr;
        }
      }
      cframe[cy*LINE_SIZE + LINE_SIZE-1] = '\n';
    }
    // clear screen and print cframe buffer
    printf("\e[2J\r");
    fwrite(cframe.data(), 1, cframe.size(), stdout);
    
    BeginDrawing();
      ClearBackground(BLACK);
      DrawTextureRec(rtex.texture, {0,0, W, -H}, {0, 0}, WHITE);
      // DrawTextEx(font, cframe.data(), {0,0}, (float)W/CELL_W_RESOLUTION*1.8, 0, WHITE);
      DrawFPS(10, 10);
    EndDrawing();
  }
  
  return 0;
}
