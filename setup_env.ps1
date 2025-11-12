# ESP-IDF 环境配置脚本 (PowerShell版本)
# 使用方法：在PowerShell中运行 .\setup_env.ps1

Write-Host "========================================" -ForegroundColor Cyan
Write-Host "ESP-IDF 环境配置脚本" -ForegroundColor Cyan
Write-Host "========================================" -ForegroundColor Cyan
Write-Host ""

# 常见的ESP-IDF安装路径
$idfPathCandidates = @(
    "C:\Espressif\frameworks\esp-idf-v5.4",
    "C:\esp\esp-idf",
    "C:\Espressif\frameworks\esp-idf-v5.1",
    "C:\Espressif\frameworks\esp-idf-v5.0",
    "C:\Espressif\frameworks\esp-idf-v4.4",
    "$env:USERPROFILE\esp\esp-idf",
    "$env:USERPROFILE\esp-idf"
)

$idfPathFound = $false
$idfPath = ""

# 检查环境变量IDF_PATH是否已设置
if ($env:IDF_PATH) {
    Write-Host "[信息] 检测到环境变量 IDF_PATH = $env:IDF_PATH" -ForegroundColor Yellow
    if (Test-Path "$env:IDF_PATH\tools\idf.py") {
        Write-Host "[成功] ESP-IDF 路径有效！" -ForegroundColor Green
        $idfPath = $env:IDF_PATH
        $idfPathFound = $true
    } else {
        Write-Host "[警告] IDF_PATH 指向的路径无效，将尝试自动查找..." -ForegroundColor Yellow
    }
}

# 尝试自动查找ESP-IDF
if (-not $idfPathFound) {
    Write-Host "[信息] 正在自动查找 ESP-IDF 安装路径..." -ForegroundColor Yellow
    foreach ($candidate in $idfPathCandidates) {
        if (Test-Path "$candidate\tools\idf.py") {
            $idfPath = $candidate
            $idfPathFound = $true
            Write-Host "[成功] 找到 ESP-IDF: $candidate" -ForegroundColor Green
            break
        }
    }
}

# 如果没找到，提示用户
if (-not $idfPathFound) {
    Write-Host ""
    Write-Host "[错误] 未找到 ESP-IDF 安装！" -ForegroundColor Red
    Write-Host ""
    Write-Host "请选择以下方式之一：" -ForegroundColor Yellow
    Write-Host "1. 使用 VS Code ESP-IDF Extension 安装（推荐）" -ForegroundColor White
    Write-Host "   - 在 VS Code 中按 F1，输入 'ESP-IDF: Configure ESP-IDF extension'" -ForegroundColor Gray
    Write-Host "   - 选择 EXPRESS 模式进行安装" -ForegroundColor Gray
    Write-Host ""
    Write-Host "2. 手动安装 ESP-IDF" -ForegroundColor White
    Write-Host "   - 下载并安装：https://docs.espressif.com/projects/esp-idf/zh_CN/latest/esp32/get-started/" -ForegroundColor Gray
    Write-Host "   - 或运行：git clone --recursive https://github.com/espressif/esp-idf.git" -ForegroundColor Gray
    Write-Host ""
    Write-Host "3. 如果已安装但路径不同，请手动设置环境变量：" -ForegroundColor White
    Write-Host "   [System.Environment]::SetEnvironmentVariable('IDF_PATH', '你的ESP-IDF路径', 'User')" -ForegroundColor Gray
    Write-Host ""
    Read-Host "按 Enter 键退出"
    exit 1
}

Write-Host ""
Write-Host "[信息] 正在配置 ESP-IDF 环境..." -ForegroundColor Yellow
Write-Host "[信息] ESP-IDF 路径: $idfPath" -ForegroundColor Yellow

# 检查并运行export脚本
$exportScript = Join-Path $idfPath "export.ps1"
if (Test-Path $exportScript) {
    Write-Host "[信息] 运行 export.ps1 配置环境变量..." -ForegroundColor Yellow
    & $exportScript
    Write-Host ""
    Write-Host "========================================" -ForegroundColor Cyan
    Write-Host "[成功] 环境配置完成！" -ForegroundColor Green
    Write-Host "========================================" -ForegroundColor Cyan
    Write-Host ""
    Write-Host "现在可以在当前终端中使用以下命令：" -ForegroundColor Green
    Write-Host "  idf.py set-target esp32c3" -ForegroundColor White
    Write-Host "  idf.py build" -ForegroundColor White
    Write-Host "  idf.py flash monitor" -ForegroundColor White
    Write-Host ""
    Write-Host "注意：每次新开终端都需要运行此脚本，或使用 VS Code ESP-IDF Extension 的终端" -ForegroundColor Yellow
    Write-Host ""
} else {
    Write-Host "[错误] 未找到 export.ps1 文件！" -ForegroundColor Red
    Write-Host "请确认 ESP-IDF 安装是否完整。" -ForegroundColor Red
    Read-Host "按 Enter 键退出"
    exit 1
}


