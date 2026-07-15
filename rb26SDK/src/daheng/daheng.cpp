#include "../../include/daheng/daheng.hpp"

#include <algorithm>
#include <cstring>

namespace {
void MirrorBgr(void* image, int width, int height) {
    auto* pixels = static_cast<uint8_t*>(image);
    for (int y = 0; y < height; ++y) {
        for (int left = 0, right = width - 1; left < right; ++left, --right) {
            for (int channel = 0; channel < 3; ++channel) {
                std::swap(
                    pixels[(static_cast<size_t>(y) * width + left) * 3 + channel],
                    pixels[(static_cast<size_t>(y) * width + right) * 3 + channel]);
            }
        }
    }
}

void FlipBgr(void* image, int width, int height) {
    auto* pixels = static_cast<uint8_t*>(image);
    const size_t row_size = static_cast<size_t>(width) * 3;
    for (int top = 0, bottom = height - 1; top < bottom; ++top, --bottom) {
        std::swap_ranges(
            pixels + static_cast<size_t>(top) * row_size,
            pixels + static_cast<size_t>(top + 1) * row_size,
            pixels + static_cast<size_t>(bottom) * row_size);
    }
}
}  // namespace

namespace sdk{
    DahengCamera::~DahengCamera() {
        if (acquiring_) {
            GXSendCommand(hDevice, GX_COMMAND_ACQUISITION_STOP);
            acquiring_ = false;
        }

        free(frameData.pImgBuf);
        frameData.pImgBuf = nullptr;
        free(pRaw8Buffer);
        pRaw8Buffer = nullptr;
        if (device_open_) {
            GXCloseDevice(hDevice);
            device_open_ = false;
            hDevice = nullptr;
        }
        GXCloseLib();
    }

    bool DahengCamera::CameraInit( char *sn, 
                            bool autoWhiteBalance , 
                            int expoosureTime , 
                            double gainFactor , 
                            double dGammaParam 
                            ) {
        camera_breand =  Daheng;
        cap_sn = sn;
        // if(!CameraSDKInit()) return false;
        GX_OPEN_PARAM openParam{};
        openParam.openMode = GX_OPEN_SN;//通过序列号打开设备
        openParam.accessMode = GX_ACCESS_EXCLUSIVE;//以独占方式打开设备
        openParam.pszContent = sn;//标准C字符串，由openMode决定，可能是一个IP地址或者是相机序列号等等
        status = GXOpenDevice(&openParam, &hDevice);//通过指定唯一标识打开设备，例如指定SN、IP、MAC、Index等,hDevice是接口返回的设备句柄
        if (status != GX_STATUS_SUCCESS) {//操作成功，没有发生错误 
            std::cout<<"不存在daheng相机"<<sn<<std::endl;
            return false;
        }
        device_open_ = true;

        int64_t nPayLoadSize = 0;
        update_timer();

        //调整ROI长度和宽度,不过这种方法限制了分辨率，相当于只是用ROI区域作为相机采集图像区域
        // if(aim){
        //     GXSetInt(hDevice, GX_INT_WIDTH, 1440);
        //     GXSetInt(hDevice, GX_INT_HEIGHT, 1080);
        // }else{
        //     GXSetInt(hDevice, GX_INT_WIDTH, 1088);
        //     GXSetInt(hDevice, GX_INT_HEIGHT, 720);
        // }


        //设置相机当前输出的每一帧图像数据大小，大小为GX_INT_PAYLOAD_SIZE，赋值到nPayLoadSize
        status = GXGetInt(hDevice, GX_INT_PAYLOAD_SIZE, &nPayLoadSize);
        if (status != GX_STATUS_SUCCESS) {
            return false;
        }

        //pImgBuf是图像数据指针（开启帧信息后，pImgBuf 包含图像数据和帧信息数据）
        frameData.pImgBuf = malloc((size_t) nPayLoadSize);
        if (frameData.pImgBuf == nullptr) {
            return false;
        }
        // GXGetInt(hDevice, GX_INT_SENSOR_WIDTH, &sensorWidth);
        // GXGetInt(hDevice, GX_INT_SENSOR_HEIGHT, &sensorHeight);

        pRaw8Buffer = malloc(nPayLoadSize);
        if (pRaw8Buffer == nullptr) {
            return false;
        }

        GXGetEnum(hDevice, GX_ENUM_PIXEL_FORMAT, &PixelFormat);//获取当前的PixelFormat
        GXGetEnum(hDevice, GX_ENUM_PIXEL_COLOR_FILTER, &ColorFilter);//获取当前的Bayer 格式
        GXSetEnum(hDevice, GX_ENUM_ACQUISITION_MODE, GX_ACQ_MODE_CONTINUOUS);///设置采集模式为连续模式GX_ACQ_MODE_CONTINUOUS

        // FrameValidFormatChoice();

        //使能采集帧率调节模式
        // status = GXSetEnum(hDevice, GX_ENUM_ACQUISITION_FRAME_RATE_MODE ,
        // GX_ACQUISITION_FRAME_RATE_MODE_ON);
        // //设置采集帧率,假设设置为 10.0，用户按照实际需求设置此值
        // status = GXSetFloat(hDevice, GX_FLOAT_ACQUISITION_FRAME_RATE, 100.0);
        // status = GXSetEnum(hDevice, GX_ENUM_AA_LIGHT_ENVIRMENT, GX_AA_LIGHT_ENVIRMENT_NATURELIGHT);
        // GXSetBool(hDevice, GX_BOOL_COLOR_TRANSFORMATION_ENABLE, false); 
        status = GXSetEnum(hDevice, GX_ENUM_LIGHT_SOURCE_PRESET, GX_LIGHT_SOURCE_PRESET_OFF);//环境光源预设关闭
        // if (status != GX_STATUS_SUCCESS) {
        //     cout<<status<<endl;
        //     return false;
        // }
        GXSetEnum(hDevice, GX_ENUM_BALANCE_WHITE_AUTO,
                    autoWhiteBalance ? GX_BALANCE_WHITE_AUTO_CONTINUOUS : GX_BALANCE_WHITE_AUTO_OFF);//设置自动白平衡使能

        GXSetFloat(hDevice, GX_FLOAT_EXPOSURE_TIME, expoosureTime);//设置曝光时间


        GXSetEnum(hDevice, GX_ENUM_GAIN_SELECTOR, GX_GAIN_SELECTOR_ALL);//增益通道选择为所有增益通道
        GX_FLOAT_RANGE gainRange;//GX_FLOAT_RANGE描述了浮点型值的最大值、最小值、步长、单位。
        GXGetFloatRange(hDevice, GX_FLOAT_GAIN, &gainRange);//GX_FLOAT_GAIN该值是一个浮点值，用于以特定于摄像机的单位设置选定的增益控制。
        GXSetFloat(hDevice, GX_FLOAT_GAIN, gainRange.dMax * gainFactor);//gainFactor为最大增益值小于1的分数，最大增益分之几

        status = GXSetBool(hDevice, GX_BOOL_GAMMA_ENABLE, true);//Gamma 使能
        GX_GAMMA_MODE_ENTRY nValue;
        nValue = GX_GAMMA_SELECTOR_USER;//自定义gamma值
        status = GXSetEnum(hDevice, GX_ENUM_GAMMA_MODE, nValue);

        GXGetInt(hDevice, GX_INT_SENSOR_HEIGHT, &this->sensorHeight);
        GXGetInt(hDevice, GX_INT_SENSOR_WIDTH, &this->sensorWidth);

        status = GXSetFloat(hDevice, GX_FLOAT_GAMMA, dGammaParam);//修改gamma值

        // cout<<status<<dGammaParam<<endl;
        status = GXSendCommand(hDevice, GX_COMMAND_ACQUISITION_START);//发送开采命令
        if (status != GX_STATUS_SUCCESS) {
            return false;
        }
        acquiring_ = true;
        // this->cap_init = true;
        return true;
    }

    bool DahengCamera::getFrameResult(CameraFrame& frame, bool flip, bool mirror) {
        if (GXGetImage(hDevice, &frameData, 100) == GX_STATUS_SUCCESS) {//在开始采集之后，通过此接口可以直接获取图像，注意此接口不能与回调采集方式混用。

            if (frameData.nStatus == GX_FRAME_STATUS_SUCCESS) {
                frame.width = static_cast<uint32_t>(frameData.nWidth);
                frame.height = static_cast<uint32_t>(frameData.nHeight);
                frame.step = frame.width * 3;
                frame.sequence = frameData.nFrameID;
                frame.encoding = "bgr8";
                frame.data.resize(static_cast<size_t>(frame.step) * frame.height);
                if (!ProcessData(
                        frameData.pImgBuf, pRaw8Buffer, frame.data.data(),
                        frameData.nWidth, frameData.nHeight, frameData.nPixelFormat,
                        static_cast<int>(ColorFilter), flip, mirror)) {
                    frame.clear();
                    return false;
                }
                update_timer();
                cap_init = true;
                return true;
            }
        }

        frame.clear();
        return false;
    }

    Mat DahengCamera::getFrame(bool flip, bool mirror) {
        CameraFrame frame;
        if (!getFrameResult(frame, flip, mirror)) {
            return {};
        }
        return Mat(
            Size(frame.width, frame.height), CV_8UC3,
            frame.data.data(), frame.step).clone();
    }
    

    bool DahengCamera::ProcessData(void *pImageBuf, void *pImageRaw8Buf, void *pImageRGBBuf, int nImageWidth, int nImageHeight,
                         int nPixelFormat, int nPixelColorFilter, bool flip , bool mirror ) {
        VxInt32 dx_status = DX_OK;
        switch (nPixelFormat) {
            //DxImageMirror:该函数为产生一个与原图像在水平方向或者垂直方向相对称的镜像图像,输入图像为 8 位的 Raw 图像或 8 位的黑白图像。
            //DxRaw16toRaw8:该函数将 Raw16 图像（实际位数为 16 位，有效位为 10 位或者 12 位）转换成 Raw8 位图像（实际位数和有效位数都是 8 位）。
            //DxRaw8toRGB24:该函数用于将 Bayer 图像转换为 RGB 图像。bFlip 是否翻转；true，将图像进行上下翻转；FALSE，不翻转
            case GX_PIXEL_FORMAT_BAYER_GR12:
            case GX_PIXEL_FORMAT_BAYER_RG12:
            case GX_PIXEL_FORMAT_BAYER_GB12:
            case GX_PIXEL_FORMAT_BAYER_BG12:
                dx_status = DxRaw16toRaw8(
                    pImageBuf, pImageRaw8Buf, nImageWidth, nImageHeight, DX_BIT_4_11);
                if (dx_status == DX_OK) {
                    dx_status = DxRaw8toRGB24Ex(
                        pImageRaw8Buf, pImageRGBBuf, nImageWidth, nImageHeight,
                        RAW2RGB_NEIGHBOUR, DX_PIXEL_COLOR_FILTER(nPixelColorFilter),
                        flip, DX_ORDER_BGR);
                }
                break;

            case GX_PIXEL_FORMAT_BAYER_GR10:
            case GX_PIXEL_FORMAT_BAYER_RG10:
            case GX_PIXEL_FORMAT_BAYER_GB10:
            case GX_PIXEL_FORMAT_BAYER_BG10:
                dx_status = DxRaw16toRaw8(
                    pImageBuf, pImageRaw8Buf, nImageWidth, nImageHeight, DX_BIT_2_9);
                if (dx_status == DX_OK) {
                    dx_status = DxRaw8toRGB24Ex(
                        pImageRaw8Buf, pImageRGBBuf, nImageWidth, nImageHeight,
                        RAW2RGB_NEIGHBOUR, DX_PIXEL_COLOR_FILTER(nPixelColorFilter),
                        flip, DX_ORDER_BGR);
                }
                break;

            case GX_PIXEL_FORMAT_BAYER_GR8:
            case GX_PIXEL_FORMAT_BAYER_RG8:
            case GX_PIXEL_FORMAT_BAYER_GB8:
            case GX_PIXEL_FORMAT_BAYER_BG8:
                dx_status = DxRaw8toRGB24Ex(
                    pImageBuf, pImageRGBBuf, nImageWidth, nImageHeight,
                    RAW2RGB_NEIGHBOUR, DX_PIXEL_COLOR_FILTER(nPixelColorFilter),
                    flip, DX_ORDER_BGR);
                break;

            case GX_PIXEL_FORMAT_MONO10:
            case GX_PIXEL_FORMAT_MONO12: {
                const DX_VALID_BIT valid_bit = nPixelFormat == GX_PIXEL_FORMAT_MONO10
                    ? DX_BIT_2_9 : DX_BIT_4_11;
                dx_status = DxRaw16toRaw8(
                    pImageBuf, pImageRaw8Buf, nImageWidth, nImageHeight, valid_bit);
                if (dx_status == DX_OK) {
                    dx_status = DxRaw8toRGB24Ex(
                        pImageRaw8Buf, pImageRGBBuf, nImageWidth, nImageHeight,
                        RAW2RGB_NEIGHBOUR, NONE, flip, DX_ORDER_BGR);
                }
                break;
            }

            case GX_PIXEL_FORMAT_MONO8:
                dx_status = DxRaw8toRGB24Ex(
                    pImageBuf, pImageRGBBuf, nImageWidth, nImageHeight,
                    RAW2RGB_NEIGHBOUR, NONE, flip, DX_ORDER_BGR);
                break;

            case GX_PIXEL_FORMAT_BGR8:
                std::memcpy(
                    pImageRGBBuf, pImageBuf,
                    static_cast<size_t>(nImageWidth) * nImageHeight * 3);
                if (flip) {
                    FlipBgr(pImageRGBBuf, nImageWidth, nImageHeight);
                }
                break;

            case GX_PIXEL_FORMAT_RGB8: {
                const auto* source = static_cast<const uint8_t*>(pImageBuf);
                auto* destination = static_cast<uint8_t*>(pImageRGBBuf);
                const size_t pixel_count = static_cast<size_t>(nImageWidth) * nImageHeight;
                for (size_t index = 0; index < pixel_count; ++index) {
                    destination[index * 3] = source[index * 3 + 2];
                    destination[index * 3 + 1] = source[index * 3 + 1];
                    destination[index * 3 + 2] = source[index * 3];
                }
                if (flip) {
                    FlipBgr(pImageRGBBuf, nImageWidth, nImageHeight);
                }
                break;
            }

            default:
                return false;
        }

        if (dx_status != DX_OK) {
            return false;
        }
        if (mirror) {
            MirrorBgr(pImageRGBBuf, nImageWidth, nImageHeight);
        }
        return true;
    }
}
