#include <chrono>
#include <cstdio>
#include <iostream>
#include <libavutil/frame.h>
#include <raylib.h>
#include <unistd.h>
#include <thread>
extern "C" {
#include <libavutil/imgutils.h>
#include <libavutil/opt.h>
#include <libavutil/frame.h>
#include <libavcodec/avcodec.h>
#include <libavformat/avformat.h>
#include <libavutil/imgutils.h>
#include <libswscale/swscale.h>
#include <libavcodec/packet.h>
}

#include "qualify.h"
#include "ambient_lightning.h"

constexpr float CELL_RATIO = 24.0f/14;

#define CARP \
  ELEMENT(REQ, char*, "path to video file", video) \
  ELEMENT(OPT, char*, "path to the font", fontname, "-f") \
  ELEMENT(OPT, bool, "invert colors", invert, "-i") \
  ELEMENT(OPT, int, "horizontal character count", resolution, "-r") \
  ELEMENT(OPT, bool, "enable ANSI color mode", color, "-c")
#include "../include/carp/carp.h"

void ppm_pipe(FILE* f, unsigned char* pix, int w, int h)
{
    assert(fprintf(f, "P6 %d %d 255\n", w, h) > 0);
    size_t sz = 3 * (size_t)w * (size_t)h;
    assert(fwrite(pix, 1, sz, f) == sz);
}

inline
const std::vector<char>& process_frame(const carps_t& config, CharacterMap& charMap, QualifyOptions qualify_options, const AVFrame& frame){
  const int W=frame.width, H=frame.height;
  
  const int CELL_W=W/config.resolution;
  const int CELL_H=CELL_W*CELL_RATIO;
  const int CELLS_H=H/CELL_H-2, CELLS_W=W/CELL_W-2;

  const size_t CHAR_SIZE = (config.color) ? sizeof("\033[38;2;255;255;255m_")-1 : 1;
  const size_t LINE_SIZE = CHAR_SIZE*CELLS_W+1;

  static std::vector<char> cframe(CELLS_H*LINE_SIZE+1, '\0');

  for(int cy=0;cy<CELLS_H;++cy){
    const int y = CELL_H*(cy+1);
    for(int cx=0;cx<CELLS_W;++cx){
      const int x = CELL_W*(cx+1);

      SubImage<AVFrame> im(frame, x, y, CELL_W, CELL_H);
      cell_hash_t hash = im_qualify<3>(qualify_options, im);
      char chr = charMap.best_match(hash);
      if(config.color){
          Color cell_color = im.GetColor(CELL_W/2, CELL_H/2);
          std::sprintf(&cframe[cy*LINE_SIZE + cx*CHAR_SIZE], "\033[38;2;%03i;%03i;%03im%c", cell_color.r, cell_color.g, cell_color.b, chr);
      }else{
          cframe[cy*(CELLS_W+1)+cx] = chr;
      }
    }
    cframe[cy*LINE_SIZE + LINE_SIZE-1] = '\n';
  }
  return cframe;
}

int main(int argc, char* argv[]) {
    struct carps_t config;
    config.fontname = strdup("Monocraft.otf");
    config.resolution = 100;
    carp_parse(&config, argc, argv);

    using namespace std::chrono_literals;

    // Register all available codecs, demuxers, and protocols
    // av_register_all();

    // Open input file and allocate format context
    AVFormatContext* format_ctx = nullptr;
    if (avformat_open_input(&format_ctx, config.video, nullptr, nullptr) < 0) {
        std::cerr << "Could not open input file: " << config.video << std::endl;
        return 2;
    }

    // Retrieve stream information
    if (avformat_find_stream_info(format_ctx, nullptr) < 0) {
        std::cerr << "Could not find stream information" << std::endl;
        return 3;
    }

    // Find video stream
    int video_stream_idx = -1;
    for (unsigned int i = 0; i < format_ctx->nb_streams; ++i) {
        if (format_ctx->streams[i]->codecpar->codec_type == AVMEDIA_TYPE_VIDEO) {
            video_stream_idx = i;
            break;
        }
    }

    if (video_stream_idx == -1) {
        std::cerr << "Could not find video stream" << std::endl;
        return 4;
    }

    // Get codec parameters and codec context
    AVCodecParameters* codecpar = format_ctx->streams[video_stream_idx]->codecpar;
    const AVCodec* codec = avcodec_find_decoder(codecpar->codec_id);
    AVCodecContext* codec_ctx = avcodec_alloc_context3(codec);
    avcodec_parameters_to_context(codec_ctx, codecpar);

    // Open codec
    if (avcodec_open2(codec_ctx, codec, nullptr) < 0) {
        std::cerr << "Could not open codec" << std::endl;
        return 5;
    }

    // FPS
    double videoFramePerSecond = av_q2d(format_ctx->streams[video_stream_idx]->r_frame_rate);
    // Base time unit
    double videoBaseTime = av_q2d(format_ctx->streams[video_stream_idx]->time_base);
    // Duration of video clip
    // size_t videoDuration = (size_t)format_ctx->streams[video_stream_idx]->duration * (videoFramePerSecond * videoBaseTime);
    const std::chrono::milliseconds frame_duration(1000 *
        format_ctx->streams[video_stream_idx]->r_frame_rate.den/format_ctx->streams[video_stream_idx]->r_frame_rate.num);

    std::cout
        << "FPS=" << videoFramePerSecond
        << "base_time=" << videoBaseTime
        << std::endl;

    size_t W=codec_ctx->width,
           H=codec_ctx->height;

    #ifndef DEBUG
    SetTraceLogLevel(LOG_WARNING);
    SetConfigFlags(FLAG_WINDOW_HIDDEN);
    #endif
    InitWindow(W,H,"character map generation");
    Font font = LoadFont(config.fontname);
    CharacterMap characterMap(font, config.invert);

    QualifyOptions qualify_options{
      .externalSampling=true,
      // .boudaryChecks=true,
      .increaseContrast=true
    };

    AVPixelFormat pixFormat;
    bool changeColorspaceDetails = false;
    switch (codec_ctx->pix_fmt)
      {
        case AV_PIX_FMT_YUVJ420P:
          pixFormat = AV_PIX_FMT_YUV420P;
          changeColorspaceDetails = true;
          break;
        case AV_PIX_FMT_YUVJ422P:
          pixFormat = AV_PIX_FMT_YUV422P;
          changeColorspaceDetails = true;
          break;
        case AV_PIX_FMT_YUVJ444P:
          pixFormat = AV_PIX_FMT_YUV444P;
          changeColorspaceDetails = true;
           break;
        case AV_PIX_FMT_YUVJ440P:
          pixFormat = AV_PIX_FMT_YUV440P;
          changeColorspaceDetails = true;
          break;
        default:
          pixFormat = codec_ctx->pix_fmt;
    }
    SwsContext* sws_ctx =
    sws_getContext(codec_ctx->width, codec_ctx->height, pixFormat, codec_ctx->width, codec_ctx->height,
                   AV_PIX_FMT_RGB24, SWS_BILINEAR, NULL, NULL, NULL);
    if(!sws_ctx)
        throw "Erorr creating sws context!";

    if (changeColorspaceDetails)
    {
        // change the range of input data by first reading the current color space and then setting it's range as yuvj.
        int dummy[4];
        int srcRange, dstRange;
        int brightness, contrast, saturation;
        sws_getColorspaceDetails(sws_ctx, (int**)&dummy, &srcRange, (int**)&dummy, &dstRange, &brightness, &contrast, &saturation);
        const int* coefs = sws_getCoefficients(SWS_CS_DEFAULT);
        srcRange = 1; // this marks that values are according to yuvj
        sws_setColorspaceDetails(sws_ctx, coefs, srcRange, coefs, dstRange,
                                   brightness, contrast, saturation);
    }

    AVFrame rgbFrame{};
    if(av_image_alloc(rgbFrame.data, rgbFrame.linesize, W, H, AV_PIX_FMT_RGB24, 1) < 0)
        throw std::runtime_error("av_image_alloc error " + std::to_string(W) + ", " + std::to_string(H));
    rgbFrame.width=W;
    rgbFrame.height=H;
    rgbFrame.format=AV_PIX_FMT_RGB24;

    printf("\033[2J\r");

    std::chrono::steady_clock::time_point last_frame_tp = std::chrono::steady_clock::now();
    
    // Allocate packet
    AVPacket packet;
    // Read frames from the video stream
    while (av_read_frame(format_ctx, &packet) >= 0) {
        if (packet.stream_index == video_stream_idx) {
            // Decode video frame

            // int got_picture;
            AVFrame frame;
            // int videoFrameBytes = avcodec_decode_video2(video_ctx, frame, &got_picture, avpkt);
            
            int ret = avcodec_send_packet(codec_ctx, &packet);
            if (ret < 0) {
                std::cerr << "Error sending packet for decoding" << std::endl;
                break;
            }

            while (ret >= 0) {
                ret = avcodec_receive_frame(codec_ctx, &frame);
                if (ret == AVERROR(EAGAIN) || ret == AVERROR_EOF) {
                    break;
                } else if (ret < 0) {
                    std::cerr << "Error during decoding" << std::endl;
                    break;
                }

                sws_scale(sws_ctx, (const uint8_t *const *)frame.data, frame.linesize,
                          0, H, rgbFrame.data, rgbFrame.linesize);

                #ifdef DEBUG
                    ClearBackground(BLACK);
                    BeginDrawing();
                    Image img{
                        .data = rgbFrame.data,
                        .width = static_cast<int>(W),
                        .height = static_cast<int>(H),
                        .mipmaps = 0,
                        .format = PIXELFORMAT_UNCOMPRESSED_R8G8B8,
                    };
                    Texture tex = LoadTextureFromImage(img);
                    DrawTexture(tex,0,0,WHITE);
                    UnloadTexture(tex);
                #endif

                // std::cerr << "frame " << codec_ctx->frame_num
                //           // << " (type=" << av_get_picture_type_char(frame->pict_type)
                //           << ", size=(" << frame.width << ", "<< frame.height << ") "
                //           << ", linesize[0]=" << frame.linesize[0] 
                //           << " pts " << frame.pts
                //           << ", duration=" << frame_duration
                //           << ", time_base=" << frame.time_base.num << "/" << frame.time_base.den
                //           << std::endl;

                // ppm_pipe(stderr, rgbFrame.data[0], rgbFrame.width, rgbFrame.height);

                const auto& cframe = process_frame(config, characterMap, qualify_options, rgbFrame);

                // wait for some time
                auto time_passed = last_frame_tp - std::chrono::steady_clock::now();
                if(frame_duration > time_passed)
                    std::this_thread::sleep_for(frame_duration - time_passed);

                last_frame_tp = std::chrono::steady_clock::now(); 

                // draw the result to the terminal
                printf("\033[%luA", H);
                fwrite(cframe.data(), 1, cframe.size(), stdout);


                #ifdef DEBUG
                    Print basic frame properties
                    std::cerr << "rgbFrame " << codec_ctx->frame_num
                              << ", size=(" << rgbFrame.width << ", "<< rgbFrame.height << ") "
                              << ", linesize={" << rgbFrame.linesize[0] << ", " << rgbFrame.linesize[1] << ", " << rgbFrame.linesize[2] << ", "  << rgbFrame.linesize[3] << "}"
                              << " pts " << rgbFrame.pts
                              << std::endl;
                    EndDrawing();
                #endif
                

                #ifdef DEBUG
                getchar();
                #else
                #endif
            }
        }

        // av_packet_unref(packet);
    }

    // Free allocated resources
    sws_freeContext(sws_ctx);
    // av_frame_free(&frame);
    avcodec_free_context(&codec_ctx);
    avformat_close_input(&format_ctx);

    CloseWindow();
    return 0;
}
