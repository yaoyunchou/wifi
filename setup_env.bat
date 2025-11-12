@echo off
REM ESP-IDF 环境配置脚本
REM 使用方法：在项目根目录运行此脚本，然后在新打开的终端中编译

REM 设置代码页为 UTF-8，解决中文乱码问题
chcp 65001 >nul

echo ========================================
echo ESP-IDF 环境配置脚本
echo ========================================
echo.

REM 常见的ESP-IDF安装路径
set "IDF_PATH_CANDIDATES[0]=C:\Espressif\frameworks\esp-idf-v5.4"
set "IDF_PATH_CANDIDATES[1]=C:\Espressif\frameworks\esp-idf-v5.1"
set "IDF_PATH_CANDIDATES[2]=C:\Espressif\frameworks\esp-idf-v5.0"
set "IDF_PATH_CANDIDATES[3]=C:\Espressif\frameworks\esp-idf-v4.4"
set "IDF_PATH_CANDIDATES[4]=%USERPROFILE%\esp\esp-idf"
set "IDF_PATH_CANDIDATES[5]=%USERPROFILE%\esp-idf"

set IDF_PATH_FOUND=0

REM 检查环境变量IDF_PATH是否已设置
if defined IDF_PATH (
    echo [信息] 检测到环境变量 IDF_PATH = %IDF_PATH%
    if exist "%IDF_PATH%\tools\idf.py" (
        echo [成功] ESP-IDF 路径有效！
        set IDF_PATH_FOUND=1
        goto :setup_env
    ) else (
        echo [警告] IDF_PATH 指向的路径无效，将尝试自动查找...
    )
)

REM 尝试自动查找ESP-IDF
if %IDF_PATH_FOUND%==0 (
    echo [信息] 正在自动查找 ESP-IDF 安装路径...
    for /L %%i in (0,1,5) do (
        call set "CURRENT_PATH=%%IDF_PATH_CANDIDATES[%%i]%%"
        if exist "!CURRENT_PATH!\tools\idf.py" (
            set "IDF_PATH=!CURRENT_PATH!"
            set IDF_PATH_FOUND=1
            echo [成功] 找到 ESP-IDF: !CURRENT_PATH!
            goto :setup_env
        )
    )
)

REM 如果没找到，提示用户
if %IDF_PATH_FOUND%==0 (
    echo.
    echo [错误] 未找到 ESP-IDF 安装！
    echo.
    echo 请选择以下方式之一：
    echo 1. 使用 VS Code ESP-IDF Extension 安装（推荐）
    echo    - 在 VS Code 中按 F1，输入 "ESP-IDF: Configure ESP-IDF extension"
    echo    - 选择 EXPRESS 模式进行安装
    echo.
    echo 2. 手动安装 ESP-IDF
    echo    - 下载并安装：https://docs.espressif.com/projects/esp-idf/zh_CN/latest/esp32c3/get-started/
    echo    - 或运行：git clone --recursive https://github.com/espressif/esp-idf.git
    echo.
    echo 3. 如果已安装但路径不同，请手动设置环境变量：
    echo    setx IDF_PATH "你的ESP-IDF路径"
    echo.
    pause
    exit /b 1
)

:setup_env
echo.
echo [信息] 正在配置 ESP-IDF 环境...
echo [信息] ESP-IDF 路径: %IDF_PATH%

REM 检查并运行export脚本
if exist "%IDF_PATH%\export.bat" (
    echo [信息] 运行 export.bat 配置环境变量...
    call "%IDF_PATH%\export.bat"
    echo.
    echo ========================================
    echo [成功] 环境配置完成！
    echo ========================================
    echo.
    echo 现在可以在当前终端中使用以下命令：
    echo   idf.py set-target esp32c3
    echo   idf.py build
    echo   idf.py flash monitor
    echo.
    echo 注意：每次新开终端都需要运行此脚本，或使用 VS Code ESP-IDF Extension 的终端
    echo.
) else (
    echo [错误] 未找到 export.bat 文件！
    echo 请确认 ESP-IDF 安装是否完整。
    pause
    exit /b 1
)

REM 保持终端打开
cmd /k


