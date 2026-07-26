#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
下载并整理 AT&T (ORL) 人脸数据集
40个人，每人10张不同角度的人脸照片
"""

import urllib.request
import zipfile
import shutil
from pathlib import Path

BASE_DIR = Path(__file__).resolve().parent


def safe_extract(zip_ref: zipfile.ZipFile, destination: Path) -> None:
    """Extract an archive while rejecting absolute paths and path traversal."""
    destination = destination.resolve()
    for member in zip_ref.infolist():
        member_path = (destination / member.filename).resolve()
        if member_path != destination and destination not in member_path.parents:
            raise ValueError(f"不安全的压缩包路径: {member.filename}")
    zip_ref.extractall(destination)


def download_att_dataset():
    """下载 AT&T (ORL) 人脸数据集"""
    
    # 数据集URL
    url = "https://www.cl.cam.ac.uk/research/dtg/attarchive/pub/data/att_faces.zip"
    zip_file = BASE_DIR / "att_faces.zip"
    extract_dir = BASE_DIR / "att_faces_temp"
    target_dir = BASE_DIR / "faces_dataset"
    
    print("=" * 60)
    print("AT&T (ORL) 人脸数据集下载工具")
    print("=" * 60)
    
    # 1. 下载数据集
    if not zip_file.exists():
        print(f"\n正在下载数据集...")
        print(f"URL: {url}")
        try:
            request = urllib.request.Request(
                url,
                headers={"User-Agent": "qt-opencv-face-recognition-dataset-downloader/1.0"},
            )
            with urllib.request.urlopen(request, timeout=30) as response, zip_file.open("wb") as output:
                total_size = int(response.headers.get("Content-Length", 0))
                downloaded = 0
                while chunk := response.read(1024 * 1024):
                    output.write(chunk)
                    downloaded += len(chunk)
                    download_progress(downloaded, total_size)
            print(f"\n✓ 下载完成: {zip_file}")
        except Exception as e:
            zip_file.unlink(missing_ok=True)
            print(f"\n✗ 下载失败: {e}")
            print("\n备选方案：请手动下载数据集")
            print(f"1. 访问: {url}")
            print(f"2. 下载 att_faces.zip 并放在当前目录")
            print(f"3. 重新运行此脚本")
            return False
    else:
        print(f"\n✓ 已存在: {zip_file}")
    
    # 2. 解压数据集
    print("\n正在校验并解压数据集...")
    try:
        with zipfile.ZipFile(zip_file, 'r') as zip_ref:
            corrupt_member = zip_ref.testzip()
            if corrupt_member:
                raise zipfile.BadZipFile(f"损坏的文件: {corrupt_member}")
            safe_extract(zip_ref, extract_dir)
        print(f"✓ 解压完成")
    except Exception as e:
        print(f"✗ 解压失败: {e}")
        return False
    
    # 3. 整理数据集结构
    print(f"\n正在整理数据集结构...")
    try:
        # 创建目标目录
        target_dir.mkdir(parents=True, exist_ok=True)
        
        # AT&T数据集结构: att_faces/sX/Y.pgm (X=1-40, Y=1-10)
        att_dir = extract_dir / "att_faces"
        if not att_dir.exists():
            att_dir = extract_dir / "orl_faces"  # 备用名称
        if not att_dir.is_dir():
            raise FileNotFoundError("压缩包中未找到 att_faces/ 或 orl_faces/ 目录")
        
        person_count = 0
        total_images = 0
        
        # 遍历每个人的文件夹
        for person_path in sorted(att_dir.iterdir()):
            person_folder = person_path.name
            if not person_path.is_dir() or not person_folder.startswith('s'):
                continue
            
            # 提取人物编号 (s1 -> person_01)
            person_num = person_folder[1:]
            person_name = f"person_{int(person_num):02d}"
            target_person_dir = target_dir / person_name
            target_person_dir.mkdir(parents=True, exist_ok=True)
            
            # 复制并重命名图片（保持PGM格式，OpenCV完全支持）
            image_count = 0
            for src in sorted(person_path.iterdir()):
                if src.is_file() and src.suffix.lower() == '.pgm':
                    # 保持PGM格式（灰度图，OpenCV可以直接读取）
                    dst = target_person_dir / f"{image_count + 1}.pgm"
                    shutil.copy2(src, dst)
                    image_count += 1
                    total_images += 1
            
            person_count += 1
            print(f"  ✓ {person_name}: {image_count} 张照片")
        
        print(f"\n✓ 数据集整理完成!")
        print(f"  - 总人数: {person_count}")
        print(f"  - 总照片数: {total_images}")
        print(f"  - 保存位置: {target_dir.resolve()}")
        
    except Exception as e:
        print(f"✗ 整理失败: {e}")
        return False
    
    # 4. 清理临时文件
    print(f"\n正在清理临时文件...")
    try:
        if extract_dir.exists():
            shutil.rmtree(extract_dir)
        # 可选：删除zip文件
        # zip_file.unlink()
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

def download_progress(downloaded, total_size):
    """显示下载进度"""
    if total_size > 0:
        percent = min(downloaded * 100.0 / total_size, 100)
        print(f"\r  进度: {percent:.1f}% ({downloaded}/{total_size} 字节)", end='')
    else:
        print(f"\r  已下载: {downloaded} 字节", end='')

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
