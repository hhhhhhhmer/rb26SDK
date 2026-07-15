#include "../../include/hik/hik.hpp"

#include <cstring>
#include <vector>

namespace {
void CopyTransformedBgr(
    const uint8_t* source, uint32_t width, uint32_t height,
    bool flip, bool mirror, std::vector<uint8_t>& destination) {
    const size_t row_size = static_cast<size_t>(width) * 3;
    destination.resize(row_size * height);
    if (!flip && !mirror) {
        std::memcpy(destination.data(), source, destination.size());
        return;
    }

    for (uint32_t y = 0; y < height; ++y) {
        const uint32_t source_y = flip ? height - 1 - y : y;
        for (uint32_t x = 0; x < width; ++x) {
            const uint32_t source_x = mirror ? width - 1 - x : x;
            std::memcpy(
                destination.data() + (static_cast<size_t>(y) * width + x) * 3,
                source + (static_cast<size_t>(source_y) * width + source_x) * 3,
                3);
        }
    }
}
}  // namespace

namespace sdk{
    HikCamera::~HikCamera() {
        capture_stop();
        MV_CC_Finalize();
    }

    bool HikCamera::ChoiceCamrea(MV_CC_DEVICE_INFO** pDeviceInfo, unsigned char* sn, size_t& cameraIndex){
        for(size_t i = 0; i < nDeviceNum; i++){
            std::cout<<"pDeviceInfo "<<i<<": "<<pDeviceInfo[i]->SpecialInfo.stUsb3VInfo.chSerialNumber<<std::endl;
            if (std::strcmp(
                    reinterpret_cast<const char*>(sn),
                    reinterpret_cast<const char*>(
                        pDeviceInfo[i]->SpecialInfo.stUsb3VInfo.chSerialNumber)) == 0) {
                cameraIndex = i;
                return true;
            }
        }
        return false;

    }

    bool HikCamera::CameraInit( char *sn, 
                            bool autoWhiteBalance ,
                            int expoosureTime , 
                            double gainFactor , 
                            double dGammaParam 
                            ){

        cap_sn = sn;
        camera_breand =  Hik;
        // if(!CameraSDKInit()) return false;
        nRet = MV_CC_EnumDevices(MV_USB_DEVICE, &device_list);//枚举设备数量
        if(nRet != MV_OK) {
            std::cout<<"hik EnumDevices failed"<<std::endl;
            return false;
        }
        if(device_list.nDeviceNum == 0) {
        std::cout<<"设备数量为0" <<std::endl;
            return false;
        }
        this->nDeviceNum = device_list.nDeviceNum;
        std::cout<<"device_list.nDeviceNum "<<nDeviceNum <<std::endl;
        size_t cameraIndex = 0;
        bool exist = ChoiceCamrea(device_list.pDeviceInfo, (unsigned char*)sn, cameraIndex);
        std::cout<<"camrea exist "<<exist<<std::endl;
        if(!exist){
            std::cout<<"不存在hik相机"<<sn<<std::endl;
                return false;
        }

        nRet = MV_CC_CreateHandle(&camera_handle_, device_list.pDeviceInfo[cameraIndex]);
        // memset(&device_list, 0, sizeof(MV_CC_DEVICE_INFO_LIST));
        // nRet = MV_CC_EnumDevicesEx2(MV_GIGE_DEVICE|MV_USB_DEVICE, &device_list, sn, SortMethod_SerialNumber);
        
        if(nRet != MV_OK) {
            std::cout<<"Create handle failed"<<std::endl;
            return false;
        }
        handle_created_ = true;


        //打开相机
        nRet = MV_CC_OpenDevice(camera_handle_);
        if(nRet != MV_OK) {
            printf("Open Device fail! nRet [0x%x]\n", nRet);
            return false;
        }
        device_open_ = true;
        update_timer();

        if(!capture_start(autoWhiteBalance, expoosureTime, gainFactor, dGammaParam) ){
            std::cout<<"capture_start error"<<std::endl;
                return false;
        }
            
        
        // if(!capture_stop()){
        //     std::cout<<"capture_stop"<<std::endl;
        //     return false;
        // }
        

        MVCC_INTVALUE_EX width{}, height{};
        MV_CC_GetIntValueEx(camera_handle_, "Width", &width);
        MV_CC_GetIntValueEx(camera_handle_, "Height", &height);
        this->sensorWidth = width.nCurValue;
        this->sensorHeight = height.nCurValue;
        // cap_init = true;
        return true;
    }

    bool HikCamera::capture_stop()
    {
        bool success = true;
        if (grabbing_) {
            nRet = MV_CC_StopGrabbing(camera_handle_);
            if (nRet != MV_OK) {
                printf("MV_CC_StopGrabbing fail! nRet = [0x%x]\n", nRet);
                success = false;
            }
            grabbing_ = false;
        }

        if (device_open_) {
            nRet = MV_CC_CloseDevice(camera_handle_);
            if (nRet != MV_OK) {
                printf("MV_CC_CloseDevice fail! nRet = [0x%x]\n", nRet);
                success = false;
            }
            device_open_ = false;
        }

        if (handle_created_) {
            nRet = MV_CC_DestroyHandle(camera_handle_);
            if (nRet != MV_OK) {
                printf("MV_CC_DestroyHandle fail! nRet = [0x%x]\n", nRet);
                success = false;
            }
            handle_created_ = false;
            camera_handle_ = nullptr;
        }
        return success;
    }

    bool HikCamera::capture_start(
        bool auto_white_balance, double exposure_us_, double gain, double gamma)
    {

        // unsigned int ret;

        // MV_CC_DEVICE_INFO_LIST device_list;

        // ret = MV_CC_CreateHandle(&camera_handle_, device_list.pDeviceInfo[0]);//创建设备句柄
        // if (ret != MV_OK) return false;

        // ret = MV_CC_OpenDevice(camera_handle_);
        // if (ret != MV_OK) return false;

        // set_enum_value("BalanceWhiteAuto", MV_BALANCEWHITE_AUTO_CONTINUOUS);

        /**
         * 自动白平衡
            分为“关闭”、“一次”和“连续”三种模式。
            关闭
            选择“关闭”时，可通过白平衡分量选项和白平衡分量设置红、黄、蓝各分量数值。
            一次
            选择“一次”时，相机根据当前场景运行一段时间后停止自动白平衡。
            连续
            选择“连续”时，相机根据当前场景，自动进行白平衡调整。可通过白平衡分量选项和
            白平衡分量查看红、黄、蓝各分量数值。
        */
        nRet = MV_CC_SetEnumValue(
            camera_handle_, "BalanceWhiteAuto",
            auto_white_balance ? MV_BALANCEWHITE_AUTO_CONTINUOUS : MV_BALANCEWHITE_AUTO_OFF);
        if (nRet != MV_OK) {
            printf("BalanceWhiteAuto fail! nRet = [0x%x]\n", nRet);
            // return false;
        }
        // set_enum_value("ExposureAuto", MV_EXPOSURE_AUTO_MODE_OFF);
        nRet = MV_CC_SetEnumValue(camera_handle_, "ExposureAuto", MV_EXPOSURE_AUTO_MODE_OFF);//关闭自动曝光
        if (nRet != MV_OK) {
            printf("ExposureAuto fail! nRet = [0x%x]\n", nRet);
            // return false;
        }
        // set_enum_value("GainAuto", MV_GAIN_MODE_OFF);

        // MVCC_ENUMENTRY gammaEnableSupport;
        // nRet = MV_CC_IsFeatureSupported(camera_handle_, "GammaEnable", &gammaEnableSupport);
        nRet = MV_CC_SetEnumValue(camera_handle_, "GainAuto", MV_GAIN_MODE_OFF);//关闭自动增益
        if (nRet != MV_OK) {
            printf("GainAuto fail! nRet = [0x%x]\n", nRet);
            // return false;
        }
        // set_float_value("ExposureTime", exposure_us_);
        nRet = MV_CC_SetBoolValue(camera_handle_, "GammaEnable", true);//gamma使能
        if (nRet != MV_OK) {
            printf("GammaEnable fail! nRet = [0x%x]\n", nRet);
            // return false;
        }  
        nRet = MV_CC_SetEnumValue(camera_handle_, "GammaSelector", MV_GAMMA_SELECTOR_USER);//gamma选择器 用户模式
        if (nRet != MV_OK) {
            printf("GammaSelector fail! nRet = [0x%x]\n", nRet);
            // return false;
        }
        
        nRet = MV_CC_SetFloatValue(camera_handle_, "Gamma", gamma);//gamma调节
        if (nRet != MV_OK) {
            printf("Gamma fail! nRet = [0x%x]\n", nRet);
            // return false;
        }
        nRet = MV_CC_SetFloatValue(camera_handle_, "ExposureTime", exposure_us_);//设置曝光
        if (nRet != MV_OK) {
            printf("ExposureTime fail! nRet = [0x%x]\n", nRet);
            // return false;
        }
        // set_float_value("Gain", gain_);
        MVCC_FLOATVALUE gainRange;
        nRet = MV_CC_GetFloatValue(camera_handle_,"AutoGainUpperLimit", &gainRange);//获取增益值范围
        if (nRet != MV_OK) {
            printf("AutoGainUpperLimit fail! nRet = [0x%x]\n", nRet);
            // return false;
        }
        nRet = MV_CC_SetFloatValue(camera_handle_, "Gain", gainRange.fMax*gain);//设置增益，取值限定为0～1
        if (nRet != MV_OK) {
            printf("Gain fail! nRet = [0x%x]\n", nRet);
            return false;
        }
        // MV_CC_SetFrameRate(camera_handle_, 150);

        
        nRet = MV_CC_StartGrabbing(camera_handle_);
        if (nRet != MV_OK) {
            printf("MV_CC_StartGrabbing fail! nRet = [0x%x]\n", nRet);
            return false;
        }
        grabbing_ = true;
        return true;
    }

    bool HikCamera::getFrameResult(CameraFrame& frame, bool flip, bool mirror) {
        unsigned int nMsec = 100;

        nRet = MV_CC_GetImageBuffer(camera_handle_, &raw, nMsec);
        if (nRet != MV_OK) {
            error_num++;
            frame.clear();
            return false;
        }

        const uint32_t width = raw.stFrameInfo.nExtendWidth != 0
            ? raw.stFrameInfo.nExtendWidth : raw.stFrameInfo.nWidth;
        const uint32_t height = raw.stFrameInfo.nExtendHeight != 0
            ? raw.stFrameInfo.nExtendHeight : raw.stFrameInfo.nHeight;
        const size_t output_size = static_cast<size_t>(width) * height * 3;
        frame.width = width;
        frame.height = height;
        frame.step = width * 3;
        frame.sequence = raw.stFrameInfo.nFrameNum;
        frame.encoding = "bgr8";

        std::vector<uint8_t> transformed_source;
        auto& conversion_buffer = flip || mirror ? transformed_source : frame.data;
        conversion_buffer.resize(output_size);

        bool converted_ok = true;
        int conversion_result = MV_OK;
        if (raw.stFrameInfo.enPixelType == PixelType_Gvsp_BGR8_Packed) {
            if (raw.stFrameInfo.nFrameLen < output_size) {
                converted_ok = false;
            } else {
                std::memcpy(conversion_buffer.data(), raw.pBufAddr, output_size);
            }
        } else {
            MV_CC_PIXEL_CONVERT_PARAM_EX parameters{};
            parameters.nWidth = width;
            parameters.nHeight = height;
            parameters.enSrcPixelType = raw.stFrameInfo.enPixelType;
            parameters.pSrcData = raw.pBufAddr;
            parameters.nSrcDataLen = raw.stFrameInfo.nFrameLen;
            parameters.enDstPixelType = PixelType_Gvsp_BGR8_Packed;
            parameters.pDstBuffer = conversion_buffer.data();
            parameters.nDstBufferSize = static_cast<unsigned int>(conversion_buffer.size());
            conversion_result = MV_CC_ConvertPixelTypeEx(camera_handle_, &parameters);
            converted_ok = conversion_result == MV_OK && parameters.nDstLen >= output_size;
        }

        nRet = MV_CC_FreeImageBuffer(camera_handle_, &raw);
        if (nRet != MV_OK) {
            std::cout << "MV_CC_FreeImageBuffer failed: " << nRet << std::endl;
        }

        if (!converted_ok) {
            std::cout << "hik pixel conversion failed: " << conversion_result << std::endl;
            frame.clear();
            return false;
        }

        if (flip || mirror) {
            CopyTransformedBgr(
                transformed_source.data(), width, height, flip, mirror, frame.data);
        }

        update_timer();
        cap_init = true;
        return true;
    }

    cv::Mat HikCamera::getFrame(bool flip, bool mirror) {
        CameraFrame frame;
        if (!getFrameResult(frame, flip, mirror)) {
            return {};
        }
        return cv::Mat(
            cv::Size(frame.width, frame.height), CV_8UC3, frame.data.data(), frame.step).clone();
    }
}
