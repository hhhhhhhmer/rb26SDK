# rb26SDK
## 简介
该仓库为26赛季自瞄所需C++相机驱动，实现工业相机初始化、参数设置、图像采集并转换成opencv cv::Mat格式，相机SDK包括海康相机、大恒相机。

## 🌟该项目的亮眼之处？
- 📦&ensp;大恒与海康驱动分别封装成sdk::DahengCamrea、sdk::HikCamrea类，并继承sdk::Camrea类，用户可通过实例化模版类继承的普通类sdk::CameraExmple\<sdk::DahengCamrea或sdk::HikCamrea>并调用实例化类的成员方法来启动相机，框架逻辑清晰方便阅读和使用
- 📃&ensp;注释多，不需要耗费太多精力来阅读
- 📷&ensp;含单相机与多相机启动示例代码

## 须知
1.确保相机依赖全部已安装完毕、sdk软件正常\
2、该sdk在hik MV-CS-016-10UC上测试gamma功能不可用\
3、确保相机线usb端连接电脑的USB 3.0接口\
4、有的电脑存在hik相机设备检测数量比实际设备数量多1的情况，不影响正常使用\
5、曝光时间单位是us，增益取值限定在0~1之间
## 👐运行环境 
1.ubuntu20.04、22.04\
2.Intel NUC

## ⏫项目依赖
- OpenCV
- 大恒sdk
- 海康sdk
- cmake
- ROS2 Humble（使用 ROS2 图像发布节点时需要）

## ROS2 图像发布

节点支持通过参数选择海康或大恒相机，并发布标准
`sensor_msgs/msg/Image` 与 `sensor_msgs/msg/CameraInfo`。图像统一为 `bgr8`，
ROS2 层直接使用 SDK 的 `CameraFrame` 结果，不经过 `cv::Mat`。

编译：

```bash
source /opt/ros/humble/setup.bash
colcon build --packages-select rb26_camera
source install/setup.bash
```

启动海康相机：

```bash
ros2 launch rb26_camera camera.launch.py \
  camera_brand:=hik \
  serial_number:=DA7188471 \
  image_topic:=/camera/image_raw
```

启动大恒相机：

```bash
ros2 launch rb26_camera camera.launch.py \
  camera_brand:=daheng \
  serial_number:=KE0210010003 \
  image_topic:=/camera/image_raw
```

其他 ROS2 程序可订阅 `/camera/image_raw`，相机标定信息位于
`/camera/camera_info`。例如：

```bash
ros2 topic hz /camera/image_raw
ros2 run rqt_image_view rqt_image_view /camera/image_raw
```

### ROS2 参数

| 参数 | 类型 | 默认值 | 含义与取值 |
| --- | --- | --- | --- |
| `camera_brand` | string | `hik` | 相机品牌，只能为 `hik` 或 `daheng`。 |
| `serial_number` | string | 无 | 相机序列号，必填，用于从同品牌设备中选择相机。 |
| `image_topic` | string | `image_raw` | 图像发布话题。对应的 CameraInfo 话题位于同一命名空间下，例如 `/camera/image_raw` 对应 `/camera/camera_info`。 |
| `frame_id` | string | `camera_optical_frame` | 写入 Image 和 CameraInfo 消息头的 TF 坐标系名称。 |
| `camera_info_url` | string | 空字符串 | 相机标定 YAML 地址。留空时发布未标定的 CameraInfo；本地文件使用 `file:///绝对路径/camera.yaml`。 |
| `flip` | bool | `false` | 是否将画面上下翻转。命令行使用 `true` 或 `false`。 |
| `mirror` | bool | `false` | 是否将画面左右镜像。命令行使用 `true` 或 `false`。 |
| `auto_white_balance` | bool | `false` | 是否启用相机连续自动白平衡。关闭后使用相机当前的手动白平衡设置。 |
| `exposure_time` | int | `2000` | 曝光时间，单位为微秒，必须大于 0，并且需要处于相机型号支持的范围内。 |
| `gain` | double | `1.0` | 增益比例，范围为 `0.0` 到 `1.0`；`0.0` 对应零增益，`1.0` 对应相机允许的最大增益。 |
| `gamma` | double | `1.0` | Gamma 参数，必须大于 0。部分海康相机型号可能不支持 Gamma，驱动会输出厂商 SDK 的提示。 |
| `qos_depth` | int | `5` | ROS2 Sensor Data QoS 的消息队列深度，必须大于 0。接收程序处理较慢时可适当增大，但会增加延迟和内存占用。 |

通过 launch 启动时，在参数名后使用 `:=` 传值：

```bash
ros2 launch rb26_camera camera.launch.py \
  camera_brand:=hik \
  serial_number:=DA7188471 \
  image_topic:=/camera/image_raw \
  frame_id:=camera_optical_frame \
  camera_info_url:=file:///home/rm/camera_calibration.yaml \
  auto_white_balance:=true \
  exposure_time:=5000 \
  gain:=0.7 \
  gamma:=1.0 \
  flip:=false \
  mirror:=false \
  qos_depth:=5
```

也可以不使用 launch，直接给节点传入 ROS2 参数：

```bash
ros2 run rb26_camera camera_node --ros-args \
  -p camera_brand:=daheng \
  -p serial_number:=KE0210010003 \
  -p image_topic:=/camera/image_raw \
  -p exposure_time:=5000 \
  -p gain:=0.7
```

当前版本在节点启动时读取这些参数，不支持运行中动态修改。更改参数或标定
YAML 后，需要重新启动节点。


### To-do List
- [ ] 大恒相机的降噪功能没试验过 在c软件开发说明书226页
- [x] ros2 为相机实例构建 image_transport::CameraPublisher，直接把 SDK 帧结果发布为 sensor_msgs::msg::Image
- [ ] 大恒ProcessData使用std::funsion<>+std::unordered_map哈希表映射
