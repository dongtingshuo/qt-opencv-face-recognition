/**
 * @file main.cpp
 * @brief 程序入口文件
 * 
 * 人脸识别系统主程序
 * 使用Qt框架构建GUI界面，OpenCV实现图像处理和深度学习推理
 */

#include "mainwindow.h"
#include <QApplication>

/**
 * @brief 主函数 - 程序入口
 * 
 * @param argc 命令行参数个数
 * @param argv 命令行参数数组
 * @return 程序退出码（0表示正常退出）
 * 
 * 工作流程：
 * 1. 创建Qt应用程序对象
 * 2. 创建主窗口对象
 * 3. 显示主窗口
 * 4. 进入Qt事件循环（等待用户交互）
 */
int main(int argc, char *argv[])
{
    // 创建Qt应用程序对象
    // 负责初始化Qt框架、处理系统事件
    QApplication a(argc, argv);
    QApplication::setApplicationName("Qt OpenCV Face Recognition");
    QApplication::setApplicationVersion("0.1.0");
    QApplication::setOrganizationName("dongtingshuo");
    
    // 创建主窗口对象
    // 会自动加载UI界面、初始化深度学习模型
    MainWindow w;
    
    // 显示主窗口
    w.show();
    
    // 进入Qt事件循环
    // 程序在此阻塞，等待用户交互（按钮点击等）
    // 直到用户关闭窗口，返回退出码
    return a.exec();
}
