#include <cassert>
#include <cstring>
#include <raylib.h>
#include <raymath.h>
#include <raylib-cpp.hpp>
#include <unistd.h>

#include "coloring.h"
#include "qualify.h"

enum AsciiationMode{
  SIMPLE_GRAYSCALE,
  CHARACTER_SHAPE,
  CHARACTER_NEIGHBOR_SHAPE,
};
#define CARP \
  ELEMENT(REQ, int, "ascification mode (0=grayscale, 1=shape, 2=surrounding shape)", mode) \
  ELEMENT(OPT, char*, "path to a fontface (otherwise raylib's default)", fontname, "-f") \
  ELEMENT(OPT, int, "horizontal character count", resolution, "-r") \
  ELEMENT(OPT, bool, "enable ANSI color mode", color, "-c")
#include "../include/carp/carp.h"
constexpr float CELL_RATIO = 24.0f/14;

int main(const int argc, char* const argv[]){

  struct carps_t config;
  config.mode = AsciiationMode::CHARACTER_NEIGHBOR_SHAPE;
  config.resolution = 100;
  config.fontname = strdup("FreeMono.otf");
  carp_parse(&config, argc, argv);
  
  constexpr int W=1920/2, H=1080;

  const int CELL_W=W/config.resolution;
  const int CELL_H=CELL_W*CELL_RATIO;
  const int CELLS_H=H/CELL_H-2, CELLS_W=W/CELL_W-2;

  const size_t CHAR_SIZE = (config.color) ? sizeof("\033[38;2;255;255;255m_")-1 : 1;
  const size_t LINE_SIZE = CHAR_SIZE*CELLS_W+1;
  
  #ifndef DEBUG
  SetTraceLogLevel(LOG_WARNING);
  #endif

  // SetTargetFPS(10);
  SetConfigFlags(FLAG_MSAA_4X_HINT | FLAG_VSYNC_HINT | FLAG_WINDOW_HIDDEN);
  InitWindow(W, H, "image2ascii");
  // SetWindowState(FLAG_WINDOW_HIDDEN);
  // SetWindowOpacity()

  Camera3D cam{};
  cam.position = {5,1,5};
  cam.up = {0,1,0};
  cam.fovy = 45;
  cam.projection = CAMERA_PERSPECTIVE;

  // Material mat = LoadMaterialDefault();

  // Mesh cubeMesh = GenMeshCube(1.f, 1.f, 1.f);
  // Mesh coneMesh = GenMeshCone(1.f, 1.f, 20);
  // Mesh sphereMesh = GenMeshSphere(.5f, 20, 20);
  // Mesh cylinderMesh = GenMeshCylinder(.5f, 1.f, 20);

  RenderTexture2D rtex = LoadRenderTexture(W, H);
  Font font = LoadFont(config.fontname);

  // initialize character map
  CharacterMap characterMap(font);

  #ifdef DEBUG
  bool perf = false;
  int perf_ctl_fd, perf_ctl_ack_fd;
    if(getenv("PERF_CTL_FD")!=NULL && getenv("PERF_CTL_ACK_FD")!=NULL){
      perf = true;
      perf_ctl_fd = atoi(getenv("PERF_CTL_FD"));
      perf_ctl_ack_fd = atoi(getenv("PERF_CTL_ACK_FD"));
    }
  #endif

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


    // if(GetKeyPressed()!=KEY_SPACE)
    //   continue;
    
    BeginDrawing();
      ClearBackground(BLACK);
      DrawTextureRec(rtex.texture, {0,0, W, -H}, {0, 0}, WHITE);

    #ifdef DEBUG
      // enable performance counter
      static char ack[5];
      if(perf){
        write(perf_ctl_fd, "enable\n", 8);
        read(perf_ctl_ack_fd, ack, 5);
        assert(strcmp(ack, "ack\n") == 0);
      }
    #endif

    QualifyOptions qualify_options{
      .externalSampling = config.mode == CHARACTER_NEIGHBOR_SHAPE,
      .increaseContrast=true
    };

    std::vector<char> cframe(CELLS_H*LINE_SIZE+1, '\0');

    for(int cy=0;cy<CELLS_H;++cy){
      const int y = CELL_H*(cy+1);
      for(int cx=0;cx<CELLS_W;++cx){
        const int x = CELL_W*(cx+1);

        #ifdef DEBUG
          qualify_options.debugDraw = cx%10==0 && cy%10==0;
        #endif
        
        char chr;
        switch(config.mode){
          case SIMPLE_GRAYSCALE:{
            raylib::Vector4 avg_color{};
            for(int i=0;i<CELL_W;++i)
              for(int j=0;j<CELL_H;++j)
                avg_color += im.GetColor(x+i,y+j).Normalize()*255;
            avg_color /= (CELL_W*CELL_H);

            float lum = rgba_to_luminance(avg_color);
            chr = character_from_lightness(lum);
          }break;
          case CHARACTER_SHAPE:
          case CHARACTER_NEIGHBOR_SHAPE:{
          default:
            cell_hash_t hash = im_qualify<3>(
                                 qualify_options, 
                                 SubImage(im, x, y, CELL_W, CELL_H));
            chr = characterMap.best_match(hash);
          }break;
        }

        // output character
        if(config.color){
          Color cell_color = im.GetColor(x+CELL_W/2, y+CELL_H/2);
          std::sprintf(&cframe[cy*LINE_SIZE + cx*CHAR_SIZE], "\033[38;2;%03i;%03i;%03im%c", cell_color.r, cell_color.g, cell_color.b, chr);
        }else{
          cframe[cy*(CELLS_W+1)+cx] = chr;
        }
      }
      cframe[cy*LINE_SIZE + LINE_SIZE-1] = '\n';
    }

    #ifdef DEBUG
      if(perf){
        write(perf_ctl_fd, "disable\n", 8);
        read(perf_ctl_ack_fd, ack, 5);
        assert(strcmp(ack, "ack\n") == 0);
      }
    #endif
    // clear screen and print cframe buffer
    printf("\033[2J\r");
    fwrite(cframe.data(), 1, cframe.size(), stdout);
    
      // DrawTextEx(font, cframe.data(), {0,0}, (float)W/CELL_W_RESOLUTION*1.8, 0, WHITE);
      DrawFPS(10, 10);
    EndDrawing();
    // getchar();
  }
  return 0;
}
