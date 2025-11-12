import os
import shutil
import subprocess
import sys
import time
from pathlib import Path
from concurrent.futures import ThreadPoolExecutor, as_completed
from threading import Lock

# 配置参数（可根据电脑性能调整）
# 高性能模式：磁盘使用率低时，增加并发和缓冲区以提升速度
LARGE_FILE_THRESHOLD = 10 * 1024 * 1024  # 10MB，大于此值使用大缓冲区
LARGE_BUFFER_SIZE = 32 * 1024 * 1024  # 32MB缓冲区（大文件，提升IO吞吐量）
MEDIUM_BUFFER_SIZE = 4 * 1024 * 1024  # 4MB缓冲区（中等文件）
SMALL_BUFFER_SIZE = 256 * 1024  # 256KB缓冲区（小文件，平衡内存和性能）
MAX_WORKERS = min(32, os.cpu_count() * 4)  # 激进优化：增加线程数充分利用磁盘IO（最多32线程）
ROBOCOPY_THREADS = 32  # robocopy 线程数（可根据磁盘性能调整：16/24/32/64）

# 进度统计（线程安全）
progress_lock = Lock()
copied_files = 0
copied_size = 0
total_files = 0
total_size = 0
start_time = time.time()

def get_file_size(file_path: Path) -> int:
    """获取文件大小"""
    try:
        return file_path.stat().st_size
    except:
        return 0

def update_progress(file_size: int):
    """更新进度（线程安全）"""
    global copied_files, copied_size
    with progress_lock:
        copied_files += 1
        copied_size += file_size
        if total_files > 0:
            percent = (copied_files / total_files) * 100
            elapsed = time.time() - start_time
            speed = copied_size / elapsed / (1024 * 1024) if elapsed > 0 else 0  # MB/s
            print(f"\r📊 进度: {copied_files}/{total_files} ({percent:.1f}%) | "
                  f"速度: {speed:.2f} MB/s | 已复制: {copied_size / (1024*1024):.2f} MB", 
                  end='', flush=True)

def fast_copy_file(source_file: Path, target_file: Path, overwrite: bool = False) -> None:
    """
    高速复制单个文件：根据文件大小动态调整缓冲区，优化IO性能
    使用更大的缓冲区和优化的读写策略以充分利用磁盘IO
    """
    if target_file.exists():
        if not overwrite:
            update_progress(0)  # 跳过文件也更新计数
            return
        target_file.unlink(missing_ok=True)

    file_size = get_file_size(source_file)
    
    # 根据文件大小选择缓冲区大小（更激进的缓冲区策略）
    if file_size > LARGE_FILE_THRESHOLD:
        buffer_size = LARGE_BUFFER_SIZE  # 大文件：32MB
    elif file_size > 1024 * 1024:  # 1MB - 10MB
        buffer_size = MEDIUM_BUFFER_SIZE  # 中等文件：4MB
    else:
        buffer_size = SMALL_BUFFER_SIZE  # 小文件：256KB
    
    # 对于超小文件（<256KB），使用 shutil.copy2（保留元数据，系统优化）
    if file_size < 256 * 1024:
        try:
            shutil.copy2(source_file, target_file)
            update_progress(file_size)
            return
        except:
            pass  # 如果失败，回退到手动复制
    
    # 大文件或小文件复制失败时，使用二进制批量读写
    # 使用更大的缓冲区减少系统调用，提升IO吞吐量
    try:
        # 注意：二进制模式下 buffering 参数会被忽略，我们通过 read() 的块大小来控制
        with open(source_file, "rb") as src, open(target_file, "wb") as dst:
            # 使用更大的块进行读写，减少IO次数和系统调用
            while chunk := src.read(buffer_size):
                dst.write(chunk)
        update_progress(file_size)
    except Exception as e:
        print(f"\n⚠️ 复制失败: {source_file} -> {str(e)}")
        update_progress(0)

def copy_with_robocopy(source_dir: str, target_dir: str, overwrite: bool = False) -> bool:
    """
    使用 Windows robocopy（系统级工具，速度最快）
    返回 True 如果成功，False 如果失败或不可用
    """
    if sys.platform != 'win32':
        return False
    
    try:
        source_path = Path(source_dir).resolve()
        target_path = Path(target_dir).resolve()
        
        # robocopy 参数说明：
        # /E: 复制所有子目录（包括空目录）
        # /MT: 多线程（默认8线程，可调整）
        # /R:3 /W:1: 重试3次，等待1秒（快速失败）
        # /NP: 不显示进度百分比（减少输出）
        # /NFL /NDL /NJH /NJS: 减少日志输出
        # /XD: 排除某些目录（可选）
        
        cmd = [
            'robocopy',
            str(source_path),
            str(target_path),
            '/E',                    # 复制所有子目录
            f'/MT:{ROBOCOPY_THREADS}',  # 多线程（16/24/32/64，根据磁盘性能调整）
            '/R:3',                  # 失败重试3次
            '/W:1',                  # 重试等待1秒
            '/NP',                   # 不显示进度百分比
            '/NFL',                  # 不显示文件列表
            '/NDL',                  # 不显示目录列表
            '/NJH',                  # 不显示作业头
            '/NJS',                  # 不显示作业摘要
            '/J',                    # 使用无缓冲IO（提升大文件性能）
        ]
        
        if not overwrite:
            cmd.append('/XN')  # 不覆盖较新的文件
        
        result = subprocess.run(cmd, capture_output=True, text=True, timeout=3600)
        
        # robocopy 返回码：0-7 都是成功（0=无变化，1-7=有复制操作）
        if result.returncode <= 7:
            return True
        return False
    except (subprocess.TimeoutExpired, FileNotFoundError, Exception):
        return False

def copy_folder_fast(source_dir: str, target_dir: str, overwrite: bool = False, use_robocopy: bool = True) -> None:
    """
    高速复制文件夹：优先使用 robocopy（Windows），否则使用优化的多线程复制
    """
    global total_files, total_size, start_time, copied_files, copied_size
    
    source_path = Path(source_dir).resolve()
    target_path = Path(target_dir).resolve()

    # 校验源文件夹
    if not source_path.exists() or not source_path.is_dir():
        raise FileNotFoundError(f"源文件夹不存在或非法：{source_path}")

    # 创建目标文件夹
    target_path.mkdir(parents=True, exist_ok=True)
    
    # 尝试使用 robocopy（Windows系统，速度最快）
    if use_robocopy and sys.platform == 'win32':
        print(f"🚀 使用 Windows robocopy 高速复制（系统级优化，{ROBOCOPY_THREADS}线程）")
        print(f"源：{source_path}")
        print(f"目标：{target_path}\n")
        
        if copy_with_robocopy(source_dir, target_dir, overwrite):
            print(f"\n✅ robocopy 复制完成！")
            print(f"📁 目标文件夹：{target_path}")
            return
        else:
            print("⚠️ robocopy 不可用或失败，切换到 Python 多线程复制...\n")
    
    # Python 多线程复制（跨平台，优化版）
    print(f"🚀 开始高速复制（{MAX_WORKERS}线程+动态缓冲区，高性能模式）")
    print(f"💡 提示：如果磁盘使用率低，可增加 MAX_WORKERS 和缓冲区大小")
    print(f"源：{source_path}")
    print(f"目标：{target_path}\n")
    
    # 重置进度统计
    copied_files = 0
    copied_size = 0
    total_files = 0
    total_size = 0
    start_time = time.time()
    
    # 收集所有文件的复制任务（先遍历，再批量复制）
    copy_tasks = []
    dirs_to_create = set()
    
    print("📋 正在扫描文件...")
    for root, dirs, files in os.walk(source_path):
        relative_path = Path(root).relative_to(source_path)
        current_target_dir = target_path / relative_path
        dirs_to_create.add(current_target_dir)
        
        for file_name in files:
            src_file = Path(root) / file_name
            dst_file = current_target_dir / file_name
            file_size = get_file_size(src_file)
            copy_tasks.append((src_file, dst_file, overwrite, file_size))
            total_size += file_size
    
    total_files = len(copy_tasks)
    
    # 批量创建目录（减少IO操作）
    for dir_path in dirs_to_create:
        dir_path.mkdir(parents=True, exist_ok=True)
    
    print(f"📊 共发现 {total_files} 个文件，总大小 {total_size / (1024*1024):.2f} MB\n")
    
    # 多线程执行复制任务
    with ThreadPoolExecutor(max_workers=MAX_WORKERS) as executor:
        # 提交所有任务
        futures = {executor.submit(fast_copy_file, src, dst, overw): (src, dst) 
                   for src, dst, overw, _ in copy_tasks}
        
        # 等待完成（实时显示进度）
        for future in as_completed(futures):
            try:
                future.result()
            except Exception as e:
                src, dst = futures[future]
                print(f"\n❌ 复制失败: {src} -> {str(e)}")
    
    # 统计复制结果
    elapsed = time.time() - start_time
    avg_speed = copied_size / elapsed / (1024 * 1024) if elapsed > 0 else 0
    print(f"\n\n✅ 复制完成！")
    print(f"📊 统计：共处理 {copied_files}/{total_files} 个文件")
    print(f"💾 大小：{copied_size / (1024*1024):.2f} MB")
    print(f"⏱️  耗时：{elapsed:.2f} 秒")
    print(f"🚀 平均速度：{avg_speed:.2f} MB/s")
    print(f"📁 目标文件夹：{target_path}")

if __name__ == "__main__":
    # 用法1：直接在脚本中修改源路径和目标路径
    SOURCE_DIR = r"D:\work"  # 例：r"C:\Users\XXX\Desktop\小文件集合"
    TARGET_DIR = r"E:\work2"  # 例：r"E:\备份\小文件集合_备份"
    OVERWRITE = False  # 是否覆盖已存在文件（True=覆盖，False=跳过）

    try:
        copy_folder_fast(SOURCE_DIR, TARGET_DIR, OVERWRITE)
    except Exception as e:
        print(f"\n❌ 复制失败：{str(e)}")
        sys.exit(1)

    # 用法2：运行时通过命令行传入参数（更灵活）
    # 例：python copy_fast.py "C:\源文件夹" "D:\目标文件夹" True
    # if len(sys.argv) >= 3:
    #     source = sys.argv[1]
    #     target = sys.argv[2]
    #     overwrite = sys.argv[3].lower() == "true" if len(sys.argv) >=4 else False
    #     copy_folder_fast(source, target, overwrite)