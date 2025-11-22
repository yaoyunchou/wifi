# 项目变更日志

## 2024-12-19（最新更新）

### 修复HTTPS连接问题（第二次修复）
- **问题**：HTTPS连接失败，错误提示"No server verification option set in esp_tls_cfg_t structure"
- **错误信息**：
  ```
  E (6424) esp-tls-mbedtls: No server verification option set in esp_tls_cfg_t structure
  E (6424) esp-tls-mbedtls: Failed to set client configurations, returned [0x8017] (ESP_ERR_MBEDTLS_SSL_SETUP_FAILED)
  E (6434) esp-tls: create_ssl_handle failed
  ```
- **原因**：
  - ESP-IDF v5.5.1 的 API 与之前版本不同
  - `esp_http_client_config_t` 结构体没有 `tls_cfg` 成员
  - `ESP_TLS_CFG_DEFAULT()` 宏不存在
  - 需要在 `sdkconfig` 中启用相关配置选项
- **修复步骤**：
  1. 在 `sdkconfig` 中启用：
     - `CONFIG_ESP_TLS_INSECURE=y` - 允许不安全的TLS选项
     - `CONFIG_ESP_TLS_SKIP_SERVER_CERT_VERIFY=y` - 跳过服务器证书验证
  2. 在代码中设置：
     - `skip_cert_common_name_check = true` - 跳过证书通用名称检查
  3. **不需要**在代码中配置 `esp_tls_cfg_t` 结构体（ESP-IDF v5.5.1 会自动处理）
- **最终配置**：
  ```c
  esp_http_client_config_t config = {
      .url = HTTP_URL,
      .event_handler = http_event_handler,
      .timeout_ms = HTTP_TIMEOUT_MS,
      .skip_cert_common_name_check = true,  // 跳过证书验证（用于测试）
      .keep_alive_enable = true,
      // ... 其他配置
  };
  ```
- **注意**：
  - 当前配置跳过证书验证，仅用于测试
  - 生产环境建议启用证书验证以提高安全性
  - 如果仍然失败，可以先使用 HTTP URL 测试基本功能

### 修复HTTPS连接问题（第一次尝试）
- **问题**：HTTPS连接失败，错误提示"No server verification option set in esp_tls_cfg_t structure"
- **原因**：使用HTTPS时缺少TLS/SSL配置
- **第一次修复尝试**：
  - 尝试添加 `esp_tls.h` 头文件
  - 尝试在HTTP客户端配置中添加 `esp_tls_cfg_t` 结构体配置
  - 尝试设置 `skip_common_name = true` 和 `insecure = true`
  - **结果**：编译失败，因为ESP-IDF v5.5.1的API不同
- **经验教训**：ESP-IDF v5.x版本的API与v4.x不同，需要查看对应版本的文档

### 优化WiFi切换逻辑
- **改进**：
  - 切换WiFi前先断开当前连接
  - 添加适当的延迟确保操作完成
  - 显示WiFi断开原因代码，便于调试

## 2024-12-19（最新更新）

### 添加多WiFi网络支持
- **功能**：支持配置多个WiFi网络，如果第一个连不上会自动尝试第二个
- **实现方式**：
  - 使用WiFi配置数组存储多个WiFi网络（SSID和密码）
  - 修改WiFi事件处理函数，在连接失败时自动切换到下一个WiFi
  - 每个WiFi网络最多重试5次，失败后自动切换到下一个
  - 所有WiFi都失败后才会设置失败标志
- **配置方法**：
  - 修改 `WIFI_NETWORK_COUNT` 定义WiFi网络数量
  - 在 `wifi_networks` 数组中配置WiFi信息（按优先级排序）
- **日志输出**：
  - 显示当前尝试连接的WiFi名称
  - 显示WiFi切换信息
  - 显示成功连接的WiFi名称

### 添加功耗监控功能
- **功能**：自动统计和计算功耗，包括一天的功耗估算
- **实现方式**：
  - 记录WiFi空闲时间和HTTP请求时间
  - 基于ESP32-C3典型功耗数据计算平均电流
  - 每60秒自动输出功耗统计信息
  - 计算一天的功耗估算（mAh和mWh）
- **功耗数据**：
  - WiFi空闲：65mA
  - HTTP请求：100mA
  - 自动计算加权平均电流

## 2024-12-19（最新更新）

### 将所有文档中的ESP32改为ESP32-C3
- **修改README.md**：
  - 将标题从"ESP32 WiFi 开发项目"改为"ESP32-C3 WiFi 开发项目"
  - 将所有ESP32相关描述改为ESP32-C3
  - 将`idf.py set-target esp32`改为`idf.py set-target esp32c3`
  - 更新所有API文档链接为ESP32-C3版本
  - 更新芯片特性说明，强调ESP32-C3的单核RISC-V架构特性
  - 移除ESP32 vs ESP32-C3对比说明，统一为ESP32-C3
  
- **修改快速开始.md**：
  - 将标题从"ESP32 WiFi HTTP 项目"改为"ESP32-C3 WiFi HTTP 项目"
  - 将所有ESP32相关描述改为ESP32-C3
  - 将`idf.py set-target esp32`改为`idf.py set-target esp32c3`
  - 更新所有示例命令和说明
  
- **修改调试指南.md**：
  - 将标题从"ESP32 调试指南"改为"ESP32-C3 调试指南"
  - 将所有ESP32相关描述改为ESP32-C3
  
- **修改调试步骤.md**：
  - 将标题从"ESP32 修改代码后的调试步骤"改为"ESP32-C3 修改代码后的调试步骤"
  - 将所有ESP32相关描述改为ESP32-C3

- **修改setup_env.ps1和setup_env.bat**：
  - 将示例命令中的`idf.py set-target esp32`改为`idf.py set-target esp32c3`
  - 更新ESP-IDF文档链接为ESP32-C3版本

- **修改原因**：
  - 用户确认使用的芯片是ESP32-C3，需要统一所有文档和脚本中的芯片类型说明
  - 确保文档与实际硬件一致，避免用户混淆

## 2024-12-19（最新更新）

### 创建调试步骤文档
- **创建调试步骤.md文档**：
  - 提供完整的调试流程说明，从修改代码到查看日志的完整步骤
  - 包含快速调试流程（5个步骤）
  - 提供完整的命令示例
  - 添加调试技巧（只重新编译、只查看日志、清理编译等）
  - 提供日志输出示例，帮助用户理解正常输出应该是什么样的
  - 添加常见问题解答（找不到串口、烧录失败、监控没有输出等）
  - 提供快速参考表格，方便用户快速查找命令
  - 说明调试工作流，帮助用户建立正确的调试习惯
  - 强调使用VS Code ESP-IDF Extension终端的便利性

## 2024-12-19（最新更新）

### 优化HTTP客户端配置和错误诊断
- **增强HTTP事件处理函数**：
  - 添加详细的错误信息输出，包括错误码、错误类型和错误代码
  - 改进日志输出格式，添加中文说明，更易理解
  - 优化响应数据处理，对于大响应只显示前256字节，避免日志过长
  - 添加分块响应数据的处理日志
  
- **优化HTTP请求函数**：
  - 添加HTTP Keep-Alive支持，提升连接复用性能
  - 配置Keep-Alive参数（空闲时间、探测间隔、探测次数）
  - 显式设置HTTP请求方法为GET
  - 添加User-Agent请求头，提高服务器兼容性
  - 添加详细的请求开始和结束日志，使用分隔线清晰显示
  - 增强错误诊断功能：
    - 显示详细的错误代码和错误名称
    - 针对常见错误类型（连接失败、超时、写入失败等）提供具体的错误说明和建议
    - 显示HTTP状态码（如果获取到）
  - 优化成功日志输出，使用✓符号清晰标识成功状态

- **改进目的**：
  - 既然网络和服务器都可以访问，防火墙也没问题，通过增强日志和错误诊断，可以更准确地定位HTTP请求失败的具体原因
  - 通过Keep-Alive和User-Agent等配置，提高HTTP请求的成功率和兼容性
  - 通过详细的日志输出，方便用户快速了解请求状态和问题所在

## 2024-12-19（最新更新）

### 添加HTTP连接失败问题排查方法
- **更新README.md文档**：
  - 完善"HTTP请求失败"章节，添加详细的错误信息说明
  - 提供5种可能的原因和解决方法：
    - 原因1：服务器不可达或未运行
    - 原因2：网络路由问题
    - 原因3：超时时间太短
    - 原因4：使用测试URL进行验证
    - 原因5：HTTPS URL需要TLS支持
  - 提供详细的排查步骤
- **更新快速开始.md文档**：
  - 添加"问题3：HTTP请求失败"章节
  - 提供4个排查步骤
  - 说明如何检查服务器可访问性和网络连接

### 添加验证目标芯片设置的方法
- **更新README.md文档**：
  - 在"完成设置后"章节中添加验证目标芯片是否设置成功的方法
  - 说明查看sdkconfig文件的方法
  - 解释环境变量不是必需的，sdkconfig文件才是真正的配置源
  - 说明echo %IDF_TARGET%显示%IDF_TARGET%是正常的
- **更新快速开始.md文档**：
  - 添加验证目标芯片设置的方法
  - 说明环境变量和sdkconfig文件的关系

### 完善芯片类型不匹配错误解决方案（环境变量问题）
- **更新README.md文档**：
  - 完善"方案1"章节，提供三种解决方法
  - 方法A：检查并清除环境变量
  - 方法B：删除配置文件强制重新生成（针对ESP-IDF Extension自动设置的情况）
  - 方法C：使用强制方式绕过环境变量检查
  - 说明ESP-IDF Extension终端可能会自动设置环境变量
- **更新快速开始.md文档**：
  - 完善"问题5"章节，提供三种按顺序尝试的解决方法
  - 添加检查环境变量的步骤
  - 说明删除配置文件的方法
  - 提供强制方式的备选方案

### 完善芯片类型不匹配错误解决方案
- **更新README.md文档**：
  - 完善"方案1"章节，添加环境变量冲突的解决方法
  - 提供清除和设置IDF_TARGET环境变量的命令
  - 说明Windows CMD和PowerShell两种版本的命令
- **更新快速开始.md文档**：
  - 完善"问题5"章节，添加环境变量冲突错误的详细说明
  - 提供完整的解决步骤，包括清除和设置环境变量

### 添加芯片类型不匹配错误说明
- **更新README.md文档**：
  - 在"其他编译错误"章节中添加"芯片类型不匹配错误"说明
  - 详细说明ESP32和ESP32-C3的区别
  - 提供两种解决方案：修改项目配置或检查硬件连接
  - 说明切换芯片类型后代码可能需要调整
- **更新快速开始.md文档**：
  - 添加"问题5：芯片类型不匹配"章节
  - 提供快速解决方案
  - 说明ESP32和ESP32-C3的区别

### 添加esp_wifi/lib手动下载方法
- **更新README.md文档**：
  - 在"情况4"章节中添加"方法3：手动下载和配置（如果git命令没有反应）"
  - 提供手动克隆仓库的步骤
  - 说明如何查看和切换到正确的commit版本
  - 提供使用zip包下载的备选方案
- **更新快速开始.md文档**：
  - 在"错误4"章节中添加手动下载的详细步骤
  - 提供git clone和zip下载两种方法
  - 说明如何查看.gitmodules获取正确的commit版本

### 完善esp_wifi/lib子模块错误解决方案
- **更新README.md文档**：
  - 完善"情况4：子模块仓库句柄错误"章节，添加更详细的错误信息说明
  - 提供三种解决方法，包括清理.git/modules配置的步骤
  - 添加PowerShell和CMD两种版本的命令
  - 添加彻底清理所有子模块配置的方法（最后手段）
- **更新快速开始.md文档**：
  - 完善"错误4"章节，添加更详细的错误信息说明
  - 提供PowerShell和CMD两种版本的完整解决方案
  - 强调需要清理.git/modules配置

### 添加esp_wifi/lib子模块错误说明
- **更新README.md文档**：
  - 在"Missing submodule错误"章节中添加"情况4：子模块仓库句柄错误"
  - 说明 `fatal: could not get a repository handle for submodule` 错误的解决方法
  - 提供清理和重新初始化子模块的命令
  - 提供Windows PowerShell版本的删除命令
- **更新快速开始.md文档**：
  - 添加"错误4：子模块仓库句柄错误"章节
  - 说明问题的原因和解决方法

### 添加esp-mqtt子模块错误说明
- **更新README.md文档**：
  - 在"Missing submodule错误"章节中添加"情况3：缺少 esp-mqtt 子模块（编译时发现）"
  - 说明这是编译时发现的新问题，即使项目代码中没有使用MQTT，构建系统也需要这个子模块
  - 提供具体的修复命令
  - 强调 esp-mqtt 是必需的，必须修复才能编译成功
- **更新快速开始.md文档**：
  - 添加"错误3：缺少 esp-mqtt 子模块（编译时发现）"章节
  - 说明问题的原因和解决方法
  - 区分必需和可选的子模块

### 完善ESP-IDF子模块错误解决方案
- **更新README.md文档**：
  - 在"Missing submodule错误"章节中添加三种常见网络错误的详细解决方案：
    - 情况1：部分子模块下载失败（esp32c6-bt-lib等）的解决方法
    - 情况2：openthread子模块路径错误的解决方法
    - 情况3：如果以上都不行的备选方案
  - 提供具体的命令示例和操作步骤
- **更新快速开始.md文档**：
  - 在"问题4"章节中添加两种常见网络错误的详细说明和解决方法
  - 说明如果只是缺少ESP32-C6相关库，可以暂时忽略

### 添加ESP-IDF子模块错误解决方案
- **更新快速开始.md文档**：
  - 添加"问题4：编译错误 - Missing submodule（缺少子模块）"章节
  - 详细说明错误原因和三种解决方法：
    - 方法一：在ESP-IDF目录中更新子模块（推荐）
    - 方法二：处理网络问题导致下载失败的情况
    - 方法三：重新安装ESP-IDF（最后手段）
  - 提供完整的命令示例和操作步骤
- **更新README.md文档**：
  - 在"常见问题"章节中添加"Missing submodule（缺少子模块）错误"说明
  - 提供详细的解决步骤和命令示例
  - 说明网络问题的处理方法

### 添加ESP-IDF项目模板说明
- **更新README.md文档**：
  - 添加"ESP-IDF 项目模板说明"章节
  - 详细说明各个模板的开发语言和适用场景：
    - **template-app**：C语言，最基础模板，推荐新手
    - **fibonacci-app**：C语言，包含完整示例，**最推荐用于简单demo**
    - **arduino-as-component**：C++语言，支持Arduino库
    - **unity-app**：C语言，包含Unity测试框架
  - 提供模板选择建议，明确推荐 **fibonacci-app** 用于简单demo
  - 说明所有ESP-IDF模板都使用C/C++语言，不是Python
  - 添加创建新项目后的基本步骤说明

## 2024-12-19（最新更新）

### 添加调试功能和文档
- **创建调试配置文件**：
  - 创建 `.vscode/launch.json`：VS Code 调试器配置（支持断点调试）
  - 创建 `.vscode/tasks.json`：编译任务配置
- **创建调试指南文档**：
  - 创建 `调试指南.md`：详细的调试方法说明
  - 包含串口日志调试、断点调试、常用调试技巧等
  - 提供调试最佳实践和常见问题解决方案
- **更新项目文档**：
  - 在 `README.md` 中添加"调试方法"章节
  - 在 `README.md` 中添加"关于 Python 开发"章节，说明：
    - ESP-IDF 使用 C/C++ 语言的原因
    - MicroPython 的替代方案
    - 推荐继续使用 C 语言的建议
  - 在 `快速开始.md` 中添加"第六步：调试程序"章节
- **调试方法说明**：
  - 方法一：串口日志调试（最简单，推荐新手）
  - 方法二：VS Code 断点调试（需要硬件调试器）
  - 详细说明各种调试技巧和工具

## 2024-12-19（最新更新）

### 修复 Python 路径错误问题
- **问题**：VS Code ESP-IDF Extension 报错 `ESP-IDF Setup is not valid: spawn python.exe ENOENT`
- **原因**：VS Code 配置的 Python 路径不存在或配置错误
- **解决方案**：
  - 创建 `fix_python_path.ps1`：PowerShell 版本的 Python 路径诊断和修复脚本
  - 创建 `fix_python_path.bat`：CMD 版本的启动脚本（调用 PowerShell 版本）
  - 脚本功能：
    - 自动查找系统中所有可用的 Python 安装（包括 ESP-IDF 自带的 Python）
    - 优先选择 ESP-IDF 自带的 Python（`C:\Espressif\tools\idf-python\`）
    - 自动更新 VS Code 的 `.vscode/settings.json` 配置文件
    - 提供详细的诊断信息和修复建议
- **修复语法错误**：
  - 修复 `fix_python_path.ps1` 中数组属性访问的语法错误
  - 将 `$foundPythons.Path -notcontains $path` 改为遍历数组检查路径是否存在
- **更新文档**：
  - 在 `README.md` 中添加 "Python 路径错误" 章节，包含三种解决方法
  - 在 `快速开始.md` 中添加 "问题1：Python 路径错误" 说明
  - 更新 `setup_env.ps1`，添加 `esp-idf-v5.4` 路径支持

### 修复 setup_env.bat 中文乱码问题
- **问题**：`setup_env.bat` 脚本输出中文内容时出现乱码
- **解决方案**：在脚本开头添加 `chcp 65001 >nul` 命令，设置代码页为 UTF-8
- **修改内容**：
  - 在 `@echo off` 之后添加代码页设置命令
  - 使用 `>nul` 隐藏代码页切换提示信息
- **效果**：脚本现在可以正确显示所有中文字符，包括提示信息、错误消息等

## 2024-12-19（最新更新）

### 环境配置问题解决和工具添加
- **创建环境配置脚本**：
  - 创建 `setup_env.bat`：Windows CMD环境配置脚本
  - 创建 `setup_env.ps1`：PowerShell环境配置脚本
  - 自动检测ESP-IDF安装路径（支持多个常见路径）
  - 自动运行export脚本配置环境变量
  - 提供详细的错误提示和解决建议

- **更新README.md文档**：
  - 添加"找不到idf.py命令"的详细解决方案
  - 添加两种环境配置方法说明（VS Code Extension终端 vs 手动配置）
  - 添加HTTPS URL使用说明（需要TLS/SSL支持）
  - 完善编译错误常见问题解答
  - 添加环境配置脚本使用说明

- **HTTPS支持说明**：
  - 用户使用了HTTPS URL（飞书webhook）
  - 在README中添加HTTPS配置说明
  - 提示需要启用mbedTLS支持或使用HTTP URL测试

## 2024-12-19（最新）

### ESP32 WiFi连接和HTTP请求功能实现
- **创建完整的ESP32项目结构**：
  - 创建根目录 `CMakeLists.txt` 项目配置文件
  - 创建 `main/CMakeLists.txt` 主程序组件配置
  - 创建 `main/main.c` 主程序源代码文件

- **实现WiFi连接功能**：
  - 使用ESP-IDF WiFi API实现STA模式连接
  - 支持自动重连机制（最多重试5次）
  - 使用FreeRTOS事件组同步WiFi连接状态
  - 实现WiFi事件处理函数，监控连接、断开、获取IP等事件
  - 完善的错误处理和日志输出

- **实现定时HTTP请求功能**：
  - 使用ESP32 HTTP客户端组件发送HTTP GET请求
  - 使用ESP32硬件定时器实现精确的定时请求（默认每10秒）
  - 支持自定义HTTP URL、超时时间、请求间隔
  - 实现HTTP事件处理函数，处理连接、响应、错误等事件
  - 完整的HTTP响应内容输出和状态码显示

- **代码特性**：
  - 事件驱动架构，使用事件组和回调函数
  - 配置参数通过宏定义，易于修改
  - 详细的日志输出，方便调试和监控
  - 完善的错误处理和重试机制

- **更新README.md文档**：
  - 添加项目功能说明（WiFi连接、HTTP请求）
  - 添加详细的配置说明（WiFi、HTTP参数配置）
  - 添加功能说明章节（WiFi连接功能、HTTP请求功能、主要特性）
  - 添加代码配置说明章节（WiFi配置、HTTP配置、重连配置）
  - 添加使用示例章节（基本使用流程、预期输出示例）
  - 添加常见问题解答（WiFi连接失败、HTTP请求失败、编译错误）
  - 更新项目结构说明
  - 添加ESP32 HTTP Client API参考链接

- **主要代码文件**：
  - `CMakeLists.txt`：项目根配置文件
  - `main/CMakeLists.txt`：主程序组件配置
  - `main/main.c`：包含WiFi连接、HTTP请求、定时器回调等完整功能实现

- **配置参数**：
  - `WIFI_SSID`：WiFi网络名称（需用户配置）
  - `WIFI_PASSWORD`：WiFi密码（需用户配置）
  - `HTTP_URL`：HTTP请求地址（默认：http://httpbin.org/get）
  - `HTTP_TIMEOUT_MS`：HTTP请求超时时间（默认：5000毫秒）
  - `HTTP_INTERVAL_SEC`：HTTP请求间隔（默认：10秒）
  - `MAX_RETRY`：WiFi最大重连次数（默认：5次）

## 2024-12-19

### 初始项目创建
- 创建项目目录结构
- 添加 README.md 文件，包含ESP32开发环境配置指南
- 添加 log.md 文件用于记录项目变更
- 提供三种ESP-IDF Extension配置方式的详细说明：
  - EXPRESS（快速配置，推荐新手）
  - ADVANCED（高级配置，可自定义工具路径）
  - USE EXISTING SETUP（使用已有环境）
- 添加项目配置、编译、烧录和监控的完整流程说明
- 添加常用命令参考和注意事项

### 配置问题解决
- 更新 README.md，添加 "USE EXISTING SETUP" 模式的常见错误解决方案
- 针对 "The path for ESP-IDF is not valid: /tools/idf.py not found" 错误提供三种情况的解决方法：
  - ESP-IDF未正确安装的处理方式
  - 路径不正确的检查方法
  - 需要重新安装时的推荐操作
- 强调首次配置时使用 EXPRESS 模式的重要性

### move.py 文件复制性能优化
- **优先使用 Windows robocopy**：在 Windows 系统上自动使用系统级 robocopy 工具，速度最快
  - 支持多线程复制（默认8线程，可调整）
  - 自动处理重试和错误恢复
  - 如果 robocopy 不可用，自动回退到 Python 多线程方案
  
- **动态缓冲区优化**：
  - 大文件（>10MB）：使用 16MB 缓冲区
  - 小文件（<10MB）：使用 64KB 缓冲区，减少内存占用
  - 超小文件（<1MB）：直接使用 `shutil.copy2`，利用系统优化
  
- **线程数优化**：
  - 从最多16线程降低到最多8线程，避免磁盘IO竞争
  - 根据CPU核心数动态调整，平衡性能和资源占用
  
- **实时进度显示**：
  - 显示复制进度百分比
  - 实时显示复制速度（MB/s）
  - 显示已复制的文件数和总大小
  - 完成后显示总耗时和平均速度
  
- **批量目录创建**：
  - 先收集所有需要创建的目录，批量创建，减少IO操作
  - 优化目录创建逻辑，避免重复创建
  
- **错误处理增强**：
  - 单个文件复制失败不影响整体进程
  - 详细的错误信息输出
  - 支持超时保护（robocopy 默认1小时超时）
  
- **性能提升预期**：
  - Windows 系统：使用 robocopy 可提升 2-5 倍速度
  - Python 方案：通过优化缓冲区、线程数和IO策略，预计提升 30-50% 速度
  - 小文件场景：通过使用系统级复制工具，预计提升 50-100% 速度

### move.py 高性能模式优化（针对磁盘使用率低的情况）
- **激进线程数提升**：
  - Python 多线程：从8线程增加到最多32线程（MAX_WORKERS = min(32, os.cpu_count() * 4)）
  - robocopy 线程：从8线程增加到32线程（ROBOCOPY_THREADS = 32）
  - 目标：充分利用磁盘IO，提升并发处理能力
  
- **更大缓冲区策略**：
  - 大文件（>10MB）：缓冲区从16MB增加到32MB，减少系统调用次数
  - 中等文件（1MB-10MB）：新增4MB缓冲区，优化中等文件性能
  - 小文件（256KB-1MB）：缓冲区从64KB增加到256KB
  - 超小文件（<256KB）：继续使用 shutil.copy2 系统优化
  
- **robocopy 优化增强**：
  - 添加 `/J` 参数：使用无缓冲IO，提升大文件复制性能
  - 线程数可配置：支持16/24/32/64线程，根据磁盘性能灵活调整
  
- **性能调优建议**：
  - 如果磁盘使用率 < 30%：可以继续增加 MAX_WORKERS 和 ROBOCOPY_THREADS
  - 如果磁盘使用率 > 80%：建议降低线程数，避免IO竞争
  - 根据实际测试结果调整缓冲区大小和线程数
  
- **预期性能提升**：
  - 磁盘使用率从20%提升到60-80%，充分利用磁盘带宽
  - 复制速度从80MB/s预期提升到200-400MB/s（取决于磁盘类型和性能）
  - 对于SSD：预期可达到300-500MB/s
  - 对于高速HDD：预期可达到150-250MB/s

