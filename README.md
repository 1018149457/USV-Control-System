# USV-Control-System
STM32-based underactuated USV control and autonomous navigation system
#欠驱动养殖无人艇控制系统

##项目简介
基于 STM32F407 的双体差速无人艇控制系统，
实现自主航行、路径跟踪、姿态控制及远程通信。

## 系统组成
- STM32F407 主控
- GPS + IMU + 电子罗盘
- 双电机差速推进
- PWM 电机控制
- 无线通信模块

## 控制算法
- LOS 视线导引
- 自适应 LOS
- 串级 PID 控制
- 路径规划

## 硬件设计
- 自研 2 层控制 PCB
- 电源滤波
- 电机驱动
- 传感器接口

## 实船试验


https://github.com/user-attachments/assets/dfde5845-0bdc-4bc8-8619-0a56ce6c6810

<img width="1405" height="1280" alt="3b0010e2b0b9c6f37dae76fb3e73abc8" src="https://github.com/user-attachments/assets/5e169131-3d72-4112-95bd-e3cebabcf21e" />
<img width="1706" height="1279" alt="e638fa438d968943f9eb89fb94b6baba" src="https://github.com/user-attachments/assets/cc0ec46e-108c-4def-b5b6-d911376ba818" />


## 开发环境
STM32CubeMX / Keil / MATLAB / Python
