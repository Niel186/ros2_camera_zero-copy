# 阶段一：运行基础传输通路（Fast DDS 序列化+SHM传输）
# 编译
cd ros2_ws
colcon build --packages-select camera_demo
source install/setup.bash
# 先启动订阅者
export FASTRTPS_DEFAULT_PROFILES_FILE=/home/nielei/dailywork/ros2_ws/src/camera_demo/config/fastdds_shm.xml
ros2 run camera_demo subscriber_node
# 另开终端启动发布者
export FASTRTPS_DEFAULT_PROFILES_FILE=/home/nielei/dailywork/ros2_ws/src/camera_demo/config/fastdds_shm.xml
source ros2_ws/install/setup.bash
ros2 run camera_demo publisher_node

# 阶段二：使用Fast DDS的Data-sharing传输方式实现零拷贝
export RMW_IMPLEMENTATION=rmw_fastrtps_cpp
export RMW_FASTRTPS_USE_QOS_FROM_XML=1
export FASTRTPS_DEFAULT_PROFILES_FILE=src/camera_demo/config/fastdds_shm.xml

# 阶段三：切换为Cyclone DDS零拷贝方式
# 依赖配置参考：https://mcnahes2c11d.feishu.cn/wiki/W2lNwUScoiZNCrkO2JZcw0eMn1b
# 开启终端一：
iox-roudi -c /home/nielei/dailywork/ros2_ws/src/camera_demo/config/iox_roudi.toml
# 开启终端二
export RMW_IMPLEMENTATION=rmw_cyclonedds_cpp
export CYCLONEDDS_URI=file:///ros2_ws/src/camera_demo/config/cyclonedds_shm.xml
source ros2_ws/install/setup.bash
ros2 run camera_demo publisher_node
# 开启终端三
export RMW_IMPLEMENTATION=rmw_cyclonedds_cpp
export CYCLONEDDS_URI=file:///ros2_ws/src/camera_demo/config/cyclonedds_shm.xml
source ros2_ws/install/setup.bash
ros2 run camera_demo subscriber_node

