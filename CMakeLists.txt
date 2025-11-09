#设置cmake最低需要的版本
cmake_minimum_required(VERSION 3.10)

#设置项目名称
project(app)

#设置C标准
set(CAMKE_C_STANDARD 99)

#添加可执行文件
add_executable(app main.cpp)

#链接必要的库
target_link_libraries(app PRIVATE v4l2)