#pragma once

#include <chrono>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <opencv2/opencv.hpp>
#include <string>
#include <vector>

using  ClockPoint =  std::chrono::time_point<std::chrono::high_resolution_clock>;
#define    NowTime     std::chrono::high_resolution_clock::now()

namespace sdk
{
    struct CameraFrame {
        uint32_t width = 0;
        uint32_t height = 0;
        uint32_t step = 0;
        uint64_t sequence = 0;
        std::string encoding;
        std::vector<uint8_t> data;

        bool empty() const {
            return width == 0 || height == 0 || data.empty();
        }

        void clear() {
            width = 0;
            height = 0;
            step = 0;
            sequence = 0;
            encoding.clear();
            data.clear();
        }
    };

    class Camera{
    public:
        typedef enum{
            NullClass,
            Daheng,
            Hik,
        }CameraBrand;
        CameraBrand camera_breand =  NullClass;//相机品牌

        const char* cap_sn = nullptr;//相机序列号
        int64_t sensorWidth = -1, sensorHeight = -1; //相机分辨率
        ClockPoint time_point = NowTime;
        double fps = 0;
        bool cap_init = false;

        // virtual bool CameraSDKInit() = 0;

        virtual bool CameraInit( char *sn, 
                            bool autoWhiteBalance , 
                            int expoosureTime , 
                            double gainFactor , 
                            double dGammaParam 
                            ) = 0 ;

        virtual bool getFrameResult(
            CameraFrame& frame, bool flip = false, bool mirror = false) = 0;

        virtual ~Camera() = default;

        double update_timer(){
            fps = 1./((double) std::chrono::duration_cast< std::chrono::microseconds> ( NowTime - time_point ).count() / 1000000);
            time_point = NowTime;
            return fps;
        }


    };
} // namespace sdk
