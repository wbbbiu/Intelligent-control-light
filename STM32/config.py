import os
import sys
from pathlib import Path

def generate_compile_flags():
    # 1. 获取当前工程的根目录
    project_root = Path.cwd()
    output_file = project_root / "compile_flags.txt"

    # 2. 核心编译参数 (针对 Cortex-M4 和硬浮点)
    flags = [
        "--target=arm-none-eabi",
        "-mcpu=cortex-m4",
        "-mthumb",
        "-mfpu=fpv4-sp-d16",
        "-mfloat-abi=hard",
        "-std=gnu11",
        "-DUSE_STDPERIPH_DRIVER",
        "-DSTM32F40_41xxx"
    ]

    # 3. 注入系统级头文件路径 (必须用 -isystem)
    sys_includes = [
        "C:/Program Files/Arm/gcc-arm-none-eabi/arm-none-eabi/include",
        "C:/Program Files/Arm/gcc-arm-none-eabi/lib/gcc/arm-none-eabi/15.2.1/include"
    ]

    for inc in sys_includes:
        if Path(inc).exists():
            flags.append("-isystem")
            flags.append(inc)
        else:
            print(f"⚠️ 警告: 找不到编译器头文件路径 -> {inc}")

    # 4. 自动扫描当前工程中的所有头文件路径
    print("🔍 正在扫描工程目录中的头文件...")
    include_dirs = set()

    # 遍历当前目录及所有子目录下的 .h 文件
    for file_path in project_root.rglob("*.h"):
        # 排除掉通常不需要被 clangd 索引的目录 (如编译输出目录或 git 目录)
        if ".git" in file_path.parts or "build" in file_path.parts or "Output" in file_path.parts:
            continue
        
        # 获取头文件所在的父目录，并转换为绝对路径
        # 注意：clangd 对 Windows 的反斜杠 \ 比较敏感，统一替换为正斜杠 /
        dir_path = str(file_path.parent.absolute()).replace("\\", "/")
        include_dirs.add(dir_path)

    # 将扫描到的路径排序后加上 -I 前缀
    for inc_dir in sorted(include_dirs):
        flags.append(f"-I{inc_dir}")

    # 5. 写入 compile_flags.txt
    try:
        with open(output_file, "w", encoding="utf-8") as f:
            for flag in flags:
                f.write(flag + "\n")
        print(f"✅ 成功生成 compile_flags.txt！")
        print(f"📊 统计: 共写入 {len(flags)} 条指令 (包含 {len(include_dirs)} 个工程目录)。")
        print("💡 提示: 在编辑器中按 Ctrl+Shift+P，输入 'clangd: Restart language server' 即可生效。")
    except Exception as e:
        print(f"❌ 写入文件失败: {e}")

if __name__ == "__main__":
    generate_compile_flags()