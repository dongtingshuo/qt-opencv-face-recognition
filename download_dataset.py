#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
下载并整理 AT&T (ORL) 人脸数据集
40个人，每人10张不同角度的人脸照片
"""

import os
import urllib.request
import zipfile
import shutil
from pathlib import Path

def download_att_dataset():
    """下载 AT&T (ORL) 人脸数据集"""
    
    # 数据集URL
    url = "https://www.cl.cam.ac.uk/research/dtg/attarchive/pub/data/att_faces.zip"
    zip_file = "att_faces.zip"
    extract_dir = "att_faces_temp"
    target_dir = "faces_dataset"
    
    print("=" * 60)
    print("AT&T (ORL) 人脸数据集下载工具")
    print("=" * 60)
    
    # 1. 下载数据集
    if not os.path.exists(zip_file):
        print(f"\n正在下载数据集...")
        print(f"URL: {url}")
        try:
            urllib.request.urlretrieve(url, zip_file, reporthook=download_progress)
            print(f"\n✓ 下载完成: {zip_file}")
        except Exception as e:
            print(f"\n✗ 下载失败: {e}")
            print("\n备选方案：请手动下载数据集")
            print(f"1. 访问: {url}")
            print(f"2. 下载 att_faces.zip 并放在当前目录")
            print(f"3. 重新运行此脚本")
            return False
    else:
        print(f"\n✓ 已存在: {zip_file}")
    
    # 2. 解压数据集
    print(f"\n正在解压数据集...")
    try:
        with zipfile.ZipFile(zip_file, 'r') as zip_ref:
            zip_ref.extractall(extract_dir)
        print(f"✓ 解压完成")
    except Exception as e:
        print(f"✗ 解压失败: {e}")
        return False
    
    # 3. 整理数据集结构
    print(f"\n正在整理数据集结构...")
    try:
        # 创建目标目录
        os.makedirs(target_dir, exist_ok=True)
        
        # AT&T数据集结构: att_faces/sX/Y.pgm (X=1-40, Y=1-10)
        att_dir = os.path.join(extract_dir, "att_faces")
        if not os.path.exists(att_dir):
            att_dir = os.path.join(extract_dir, "orl_faces")  # 备用名称
        
        person_count = 0
        total_images = 0
        
        # 遍历每个人的文件夹
        for person_folder in sorted(os.listdir(att_dir)):
            person_path = os.path.join(att_dir, person_folder)
            if not os.path.isdir(person_path) or not person_folder.startswith('s'):
                continue
            
            # 提取人物编号 (s1 -> person_01)
            person_num = person_folder[1:]
            person_name = f"person_{int(person_num):02d}"
            target_person_dir = os.path.join(target_dir, person_name)
            os.makedirs(target_person_dir, exist_ok=True)
            
            # 复制并重命名图片（保持PGM格式，OpenCV完全支持）
            image_count = 0
            for img_file in sorted(os.listdir(person_path)):
                if img_file.endswith('.pgm'):
                    src = os.path.join(person_path, img_file)
                    # 保持PGM格式（灰度图，OpenCV可以直接读取）
                    dst = os.path.join(target_person_dir, f"{image_count + 1}.pgm")
                    shutil.copy2(src, dst)
                    image_count += 1
                    total_images += 1
            
            person_count += 1
            print(f"  ✓ {person_name}: {image_count} 张照片")
        
        print(f"\n✓ 数据集整理完成!")
        print(f"  - 总人数: {person_count}")
        print(f"  - 总照片数: {total_images}")
        print(f"  - 保存位置: {os.path.abspath(target_dir)}")
        
    except Exception as e:
        print(f"✗ 整理失败: {e}")
        return False
    
    # 4. 清理临时文件
    print(f"\n正在清理临时文件...")
    try:
        if os.path.exists(extract_dir):
            shutil.rmtree(extract_dir)
        # 可选：删除zip文件
        # os.remove(zip_file)
        print(f"✓ 清理完成")
    except Exception as e:
        print(f"⚠ 清理警告: {e}")
    
    # 5. 使用说明
    print("\n" + "=" * 60)
    print("数据集准备完毕！")
    print("=" * 60)
    print("\n使用步骤：")
    print("1. 在Qt程序中点击'查看数据集'按钮，确认数据已导入")
    print("2. 点击'训练模型'按钮进行训练")
    print("3. 训练完成后，从数据集中选一张图片测试识别功能")
    print("\n注意：")
    print("- AT&T数据集是灰度图像(.pgm格式)")
    print("- OpenCV可以直接读取.pgm文件")
    print("- 每个人有10张不同角度、表情的照片")
    print("- 适合用于人脸识别算法的测试和演示")
    
    return True

def download_progress(block_num, block_size, total_size):
    """显示下载进度"""
    downloaded = block_num * block_size
    percent = min(downloaded * 100.0 / total_size, 100)
    print(f"\r  进度: {percent:.1f}% ({downloaded}/{total_size} 字节)", end='')

if __name__ == "__main__":
    try:
        success = download_att_dataset()
        if success:
            print("\n\n✓ 所有操作完成！\n")
        else:
            print("\n\n✗ 操作失败，请检查错误信息\n")
    except KeyboardInterrupt:
        print("\n\n操作已取消\n")
    except Exception as e:
        print(f"\n\n✗ 发生错误: {e}\n")
