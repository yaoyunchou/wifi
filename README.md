# ESP32-C3 WiFi 开发项目

## 项目简介
这是一个基于ESP32-C3的WiFi开发项目，使用ESP-IDF框架进行开发。项目实现了以下功能：
- **WiFi连接**：自动连接指定的WiFi网络，支持断线重连
- **定时HTTP请求**：使用定时器定期发送HTTP GET请求到指定服务器
- **事件处理**：完善的WiFi连接状态监控和HTTP响应处理

## 开发环境配置

### 1. 前置要求
- Windows 10/11
- Visual Studio Code
- Python 3.8 或更高版本
- Git

### 2. ESP-IDF Extension 配置步骤

#### 方式一：EXPRESS（推荐新手）
这是最快的配置方式，适合首次使用ESP-IDF的用户。

1. **选择 EXPRESS 模式**
   - 在VS Code中打开ESP-IDF Extension设置界面
   - 点击 "EXPRESS" 选项

2. **配置路径**
   - **ESP-IDF 目录**：选择一个空文件夹，ESP-IDF将被下载到这里（例如：`C:\esp\esp-idf`）
   - **ESP-IDF Tools 目录**：选择工具存放目录（例如：`C:\esp\esp-idf-tools`）
   - **Python 可执行文件**：选择Python解释器路径（例如：`C:\Python39\python.exe`）

3. **自动安装**
   - 扩展会自动下载ESP-IDF和相关工具
   - 等待安装完成（可能需要较长时间，取决于网络速度）

#### 方式二：ADVANCED（高级用户）
提供更多配置选项，可以手动指定每个工具路径。

1. **选择 ADVANCED 模式**
2. **配置基本路径**（同EXPRESS）
3. **选择工具安装方式**
   - 自动下载ESP-IDF工具（推荐）
   - 或手动输入每个工具的路径

#### 方式三：USE EXISTING SETUP（已有环境）
如果你已经安装过ESP-IDF，可以使用此选项。

1. **选择 USE EXISTING SETUP**
2. **选择已保存的设置**或**在系统中查找ESP-IDF**

**⚠️ 常见错误解决：**

如果遇到错误提示 "The path for ESP-IDF is not valid: /tools/idf.py not found"，说明：

- **情况1：ESP-IDF未正确安装**
  - 如果桌面上的 `esp-idf` 文件夹不完整，建议使用 **EXPRESS** 模式重新安装
  - 或者删除不完整的文件夹，让扩展自动下载完整版本

- **情况2：路径不正确**
  - ESP-IDF的正确路径应该包含 `tools\idf.py` 文件
  - 例如：`C:\esp\esp-idf\tools\idf.py` 应该存在
  - 检查路径中是否有多余的空格或特殊字符

- **情况3：需要重新安装**
  - 如果找不到正确的ESP-IDF路径，建议：
    1. 返回初始界面，选择 **EXPRESS** 模式
    2. 选择一个**空文件夹**作为ESP-IDF目录（例如：`C:\esp\esp-idf`）
    3. 让扩展自动下载和安装完整版本

**推荐操作：**
- 如果这是第一次配置，**强烈建议使用 EXPRESS 模式**，让扩展自动处理所有安装步骤
- 只有在确认ESP-IDF已完整安装的情况下，才使用 USE EXISTING SETUP

### 3. 验证安装

安装完成后，在VS Code终端中运行：

```bash
idf.py --version
```

如果显示版本号，说明安装成功。

**⚠️ 如果提示找不到 `idf.py` 命令：**

这说明ESP-IDF环境变量未配置。有两种解决方法：

#### 方法一：使用VS Code ESP-IDF Extension终端（推荐）
- 在VS Code中，使用ESP-IDF Extension提供的终端
- 按 `Ctrl+Shift+P`，输入 "ESP-IDF: Open ESP-IDF Terminal"
- 这个终端已自动配置好环境变量

#### 方法二：手动配置环境变量
运行项目根目录下的环境配置脚本：

**Windows CMD:**
```bash
setup_env.bat
```

**PowerShell:**
```powershell
.\setup_env.ps1
```

脚本会自动查找ESP-IDF安装路径并配置环境变量。

**注意：** 每次新开终端都需要运行配置脚本，或使用VS Code ESP-IDF Extension的终端。

### 4. 项目配置

1. **打开项目**
   ```bash
   cd E:\work\test\esp32\wifi
   ```

2. **设置目标芯片**
   ```bash
   idf.py set-target esp32c3
   ```

3. **配置WiFi信息**
   
   在编译前，需要修改 `main/main.c` 文件中的WiFi配置：
   ```c
   #define WIFI_SSID      "YOUR_WIFI_SSID"      // 修改为你的WiFi名称
   #define WIFI_PASSWORD  "YOUR_WIFI_PASSWORD"  // 修改为你的WiFi密码
   ```
   
   同时可以配置HTTP请求参数：
   ```c
   #define HTTP_URL       "http://httpbin.org/get"  // HTTP请求URL
   #define HTTP_TIMEOUT_MS 5000                      // HTTP超时时间（毫秒）
   #define HTTP_INTERVAL_SEC 10                      // HTTP请求间隔（秒）
   ```

4. **配置项目（可选）**
   ```bash
   idf.py menuconfig
   ```
   在配置界面中可以进一步调整WiFi、网络等参数。

5. **编译项目**
   ```bash
   idf.py build
   ```

6. **烧录到设备**
   ```bash
   idf.py -p COM3 flash
   ```
   注意：将 `COM3` 替换为你的实际串口号。

7. **监控输出**
   ```bash
   idf.py -p COM3 monitor
   ```

## 项目结构

```
wifi/
├── main/
│   ├── CMakeLists.txt    # 主程序CMake配置
│   └── main.c            # 主程序源代码（WiFi连接和HTTP请求）
├── CMakeLists.txt        # 项目根CMake配置
├── sdkconfig             # ESP-IDF配置文件（编译后自动生成）
├── README.md             # 项目说明文档
└── log.md                # 项目变更日志
```

## 功能说明

### WiFi连接功能
- 自动连接配置的WiFi网络
- 支持断线自动重连（最多重试5次）
- 实时监控连接状态
- 获取IP地址后自动开始HTTP请求

### HTTP请求功能
- 使用ESP32-C3 HTTP客户端组件发送GET请求
- 支持自定义请求URL和超时时间
- 使用定时器定期发送请求（默认每10秒一次）
- 完整的HTTP响应处理和日志输出

### 主要特性
- **事件驱动**：使用FreeRTOS事件组同步WiFi连接状态
- **定时器**：使用ESP32-C3硬件定时器实现精确的定时HTTP请求
- **错误处理**：完善的错误处理和重试机制
- **日志输出**：详细的日志信息，方便调试

## 代码配置说明

### WiFi配置
在 `main/main.c` 文件中修改以下宏定义：
```c
#define WIFI_SSID      "你的WiFi名称"
#define WIFI_PASSWORD  "你的WiFi密码"
```

### HTTP配置
```c
#define HTTP_URL       "http://你的服务器地址/api"  // HTTP请求地址
#define HTTP_TIMEOUT_MS 5000                        // 请求超时时间（毫秒）
#define HTTP_INTERVAL_SEC 10                        // 请求间隔（秒）
```

### 重连配置
```c
#define MAX_RETRY 5  // WiFi最大重连次数
```

## 常用命令

- `idf.py build` - 编译项目
- `idf.py flash` - 烧录固件
- `idf.py monitor` - 查看串口输出
- `idf.py flash monitor` - 烧录并监控
- `idf.py clean` - 清理编译文件
- `idf.py fullclean` - 完全清理

## 使用示例

### 基本使用流程

1. **修改WiFi配置**
   - 打开 `main/main.c`
   - 修改 `WIFI_SSID` 和 `WIFI_PASSWORD`

2. **修改HTTP配置（可选）**
   - 修改 `HTTP_URL` 为你的服务器地址
   - 调整 `HTTP_INTERVAL_SEC` 设置请求间隔

3. **编译和烧录**
   ```bash
   idf.py build
   idf.py -p COM3 flash monitor
   ```

4. **查看运行日志**
   - 串口监视器会显示WiFi连接状态
   - 显示每次HTTP请求的响应信息

### 预期输出示例

```
I (1234) WIFI_HTTP: WiFi初始化完成，正在连接SSID: YourWiFi
I (2345) WIFI_HTTP: 获得IP地址:192.168.1.100
I (2345) WIFI_HTTP: WiFi连接成功！
I (2345) WIFI_HTTP: 定时器已启动，每 10 秒发送一次HTTP请求
I (2345) WIFI_HTTP: 开始发送HTTP请求...
I (3456) WIFI_HTTP: HTTP请求状态码 = 200, 内容长度 = 1234
```

## 常见问题

### 1. WiFi连接失败
- 检查WiFi SSID和密码是否正确
- 确认WiFi信号强度足够
- 检查路由器是否允许新设备连接

### 2. HTTP请求失败

**错误信息示例：**
```
E (16632) esp-tls: [sock=54] select() timeout
E (16632) transport_base: Failed to open a new connection: 32774
E (16632) HTTP_CLIENT: Connection failed, sock < 0
E (16632) WIFI_HTTP: HTTP请求失败: ESP_ERR_HTTP_CONNECT
```

**可能的原因和解决方法：**

#### 原因1：服务器不可达或未运行

**检查方法：**
1. 在电脑上打开浏览器，访问 `http://192.168.137.1:8080/api/v1/health`
2. 如果浏览器无法访问，说明服务器未运行或不可达

**解决方法：**
- 确认服务器程序正在运行
- 检查服务器监听的IP和端口是否正确
- 确认服务器防火墙允许8080端口访问

#### 原因2：网络路由问题

如果ESP32-C3和服务器不在同一网段，可能无法访问。

**检查方法：**
1. 查看ESP32-C3获取的IP地址（从串口日志中可以看到）
2. 确认ESP32-C3的IP和服务器IP是否在同一网段
   - ESP32-C3 IP: `192.168.x.x`
   - 服务器IP: `192.168.137.1`
   - 如果x≠137，说明不在同一网段

**示例：**
- ✅ ESP32-C3 IP: `192.168.137.26`，服务器IP: `192.168.137.1` → 同一网段，网络路由正常
- ❌ ESP32-C3 IP: `192.168.1.100`，服务器IP: `192.168.137.1` → 不同网段，无法直接访问

**解决方法：**
- 确保ESP32-C3和服务器连接到同一个WiFi网络
- 或者修改服务器IP为ESP32-C3所在网段的IP

#### 原因3：超时时间太短

**解决方法：**
在 `main/main.c` 中增加超时时间：
```c
#define HTTP_TIMEOUT_MS 10000  // 从5000增加到10000（10秒）
```

#### 原因4：使用测试URL进行验证

如果服务器暂时不可用，可以使用公共测试URL验证代码是否正常：

```c
// 使用httpbin.org进行测试（公共HTTP测试服务）
#define HTTP_URL "http://httpbin.org/get"
```

#### 原因5：如果使用HTTPS URL

需要启用TLS/SSL支持：
- 运行 `idf.py menuconfig`
- 进入 `Component config` → `mbedTLS` → 确保启用TLS支持
- 或使用HTTP URL进行测试（将 `https://` 改为 `http://`）

**排查步骤（按顺序）：**

1. **检查服务器是否可访问（最重要）**
   - 在电脑浏览器中访问：`http://192.168.137.1:8080/api/v1/health`
   - 如果浏览器无法访问，说明服务器未运行或不可达
   - 如果浏览器可以访问，说明服务器正常，问题可能在ESP32-C3端

2. **确认网络连接正常**
   - ESP32-C3 IP: `192.168.137.26` ✅
   - 服务器IP: `192.168.137.1` ✅
   - 同一网段，网络路由正常

3. **增加超时时间**
   - 在 `main/main.c` 中修改：
     ```c
     #define HTTP_TIMEOUT_MS 10000  // 从5000增加到10000（10秒）
     ```

4. **使用公共测试URL验证代码是否正常**
   - 如果服务器暂时不可用，可以先测试代码是否正常：
     ```c
     #define HTTP_URL "http://httpbin.org/get"
     ```
   - 如果测试URL可以访问，说明代码正常，问题在服务器端

### 3. Python 路径错误

#### ESP-IDF Setup is not valid: spawn python.exe ENOENT
- **问题**：VS Code ESP-IDF Extension 提示 Python 路径不存在
- **错误信息示例**：`ESP-IDF Setup is not valid: spawn C:\Espressif\tools\idf-python\3.11.2\python.exe ENOENT`
- **原因**：VS Code 配置的 Python 路径不正确或 Python 未正确安装
- **解决方法**：

  **方法一：使用自动修复脚本（推荐）**
  
  运行项目根目录下的修复脚本：
  
  ```bash
  # PowerShell（推荐）
  .\fix_python_path.ps1
  
  # 或 CMD
  fix_python_path.bat
  ```
  
  脚本会自动：
  - 查找系统中所有可用的 Python 安装
  - 优先选择 ESP-IDF 自带的 Python
  - 自动更新 VS Code 配置文件
  
  修复完成后：
  1. 重新加载 VS Code 窗口（按 `Ctrl+Shift+P`，输入 "Reload Window"）
  2. 或重启 VS Code
  3. 再次尝试使用 ESP-IDF Extension

  **方法二：手动修复**
  
  1. 找到正确的 Python 路径（通常在 `C:\Espressif\tools\idf-python\` 目录下）
  2. 在 VS Code 中按 `Ctrl+Shift+P`，输入 "Preferences: Open User Settings (JSON)"
  3. 添加或修改以下配置：
     ```json
     {
         "idf.pythonInstallPath": "C:\\Espressif\\tools\\idf-python\\3.11.2\\python.exe"
     }
     ```
  4. 将路径替换为你实际的 Python 路径
  5. 重新加载 VS Code 窗口

  **方法三：重新安装 ESP-IDF（如果 Python 确实不存在）**
  
  1. 按 `F1`，输入 "ESP-IDF: Configure ESP-IDF extension"
  2. 选择 **EXPRESS** 模式
  3. 让扩展自动下载和安装 Python 及所有工具

### 4. 编译错误

#### 找不到 idf.py 命令
- **问题**：提示 `无法识别 idf.py 为 cmdlet、函数、脚本文件`
- **解决**：
  1. 使用VS Code ESP-IDF Extension的终端（推荐）
  2. 或运行 `setup_env.bat` / `setup_env.ps1` 配置环境
  3. 确认ESP-IDF已正确安装

#### Missing submodule（缺少子模块）错误

**错误信息：**
```
CMake Error: Missing esp-mqtt submodule. Please run 'git submodule update --init --recursive' in ESP-IDF directory to fix this.
```

**原因：**
ESP-IDF 的子模块没有正确初始化，通常发生在：
- ESP-IDF 安装不完整
- 网络问题导致子模块下载失败
- ESP-IDF 更新后子模块未同步

**解决方法：**

1. **在ESP-IDF目录中更新子模块（推荐）**
   ```bash
   # 进入ESP-IDF目录（根据你的实际路径调整）
   cd C:\Espressif\frameworks\esp-idf-v5.4
   
   # 更新所有子模块
   git submodule update --init --recursive
   ```

2. **等待子模块下载完成**（可能需要较长时间，取决于网络速度）

3. **返回项目目录，重新编译**
   ```bash
   cd D:\work\work\test\esp32\wifi
   idf.py fullclean
   idf.py build
   ```

**如果遇到网络问题：**

**情况1：部分子模块下载失败（如 esp32c6-bt-lib）**

如果看到类似错误：
```
fatal: unable to access 'https://github.com/espressif/esp32c6-bt-lib.git/': Failed to connect to github.com
```

**解决方法：**
1. **多次重试**（最简单）：
   ```bash
   cd C:\Espressif\frameworks\esp-idf-v5.4
   git submodule update --init --recursive
   ```
   网络问题通常是暂时的，多试几次可能就成功了

2. **使用代理或VPN**（如果在中国大陆）：
   - 配置Git使用代理：
     ```bash
     git config --global http.proxy http://你的代理地址:端口
     git config --global https.proxy https://你的代理地址:端口
     ```
   - 然后重新运行 `git submodule update --init --recursive`

3. **只更新失败的子模块**：
   ```bash
   cd C:\Espressif\frameworks\esp-idf-v5.4
   git submodule update --init --recursive components/bt/controller/lib_esp32c6/esp32c6-bt-lib
   ```

**情况2：openthread 子模块路径错误**

如果看到：
```
fatal: not a git repository: .../openthread/openthread/...
```

**解决方法：**
```bash
cd C:\Espressif\frameworks\esp-idf-v5.4
# 清理有问题的子模块
git submodule deinit -f components/openthread/openthread
# 重新初始化
git submodule update --init --recursive components/openthread/openthread
```

**情况3：缺少 esp-mqtt 子模块（编译时发现）**

如果编译时看到：
```
CMake Error: Missing esp-mqtt submodule. Please run 'git submodule update --init --recursive' in ESP-IDF directory to fix this.
```

**说明：**
- 这是编译时发现的新问题
- esp-mqtt 是 MQTT 协议的实现库
- 即使你的项目代码中没有使用 MQTT，ESP-IDF 的构建系统也会检查所有组件的依赖关系
- 如果 mqtt 组件被包含在构建中，就需要 esp-mqtt 子模块

**解决方法：**
```bash
cd C:\Espressif\frameworks\esp-idf-v5.4
# 只更新 esp-mqtt 子模块
git submodule update --init --recursive components/mqtt/esp-mqtt
```

或者更新所有子模块：
```bash
git submodule update --init --recursive
```

**情况4：子模块仓库句柄错误（配置损坏）**

如果看到：
```
fatal: not a git repository: .../.git/modules/components/esp_wifi/lib
fatal: could not get a repository handle for submodule 'components/esp_wifi/lib'
```

**说明：**
- 子模块的 .git 配置严重损坏
- Git 无法找到子模块的仓库配置
- 需要彻底清理并重新初始化

**解决方法（按顺序尝试）：**

**方法1：清理子模块配置并重新初始化**
```bash
cd C:\Espressif\frameworks\esp-idf-v5.4

# 清理子模块配置
git submodule deinit -f components/esp_wifi/lib

# 删除损坏的.git/modules配置（如果存在）
# Windows CMD:
rmdir /s /q .git\modules\components\esp_wifi\lib

# 或者 PowerShell:
# Remove-Item -Recurse -Force .git\modules\components\esp_wifi\lib -ErrorAction SilentlyContinue

# 删除子模块目录
rmdir /s /q components\esp_wifi\lib

# 重新初始化
git submodule update --init --recursive components/esp_wifi/lib
```

**方法2：PowerShell 版本（推荐）**
```powershell
cd C:\Espressif\frameworks\esp-idf-v5.4

# 清理子模块配置
git submodule deinit -f components/esp_wifi/lib

# 删除损坏的配置和目录
Remove-Item -Recurse -Force .git\modules\components\esp_wifi\lib -ErrorAction SilentlyContinue
Remove-Item -Recurse -Force components\esp_wifi\lib -ErrorAction SilentlyContinue

# 重新初始化
git submodule update --init --recursive components/esp_wifi/lib
```

**方法3：手动下载和配置（如果git命令没有反应）**

如果 `git submodule update` 命令没有反应或一直卡住，可以手动下载：

```bash
cd C:\Espressif\frameworks\esp-idf-v5.4

# 1. 确保目录存在
mkdir -p components\esp_wifi\lib

# 2. 进入目录
cd components\esp_wifi\lib

# 3. 手动克隆仓库（使用GitHub镜像或直接克隆）
# 方法A：直接克隆（如果网络正常）
git clone https://github.com/espressif/esp32-wifi-lib.git .

# 方法B：如果GitHub访问慢，可以使用镜像或下载zip包
# 访问 https://github.com/espressif/esp32-wifi-lib
# 下载zip包，解压到 components\esp_wifi\lib 目录

# 4. 检查并切换到正确的提交（重要！）
# 查看ESP-IDF需要的提交版本
cd C:\Espressif\frameworks\esp-idf-v5.4
git config --file .gitmodules --get submodule.components/esp_wifi/lib.branch
# 或者查看 .gitmodules 文件中的 commit 信息

# 5. 切换到正确的提交
cd components\esp_wifi\lib
git checkout <commit-hash>  # 替换为实际的commit hash
```

**更简单的方法：使用git clone指定commit**

```bash
cd C:\Espressif\frameworks\esp-idf-v5.4

# 删除旧目录（如果存在）
rmdir /s /q components\esp_wifi\lib

# 克隆并直接切换到指定commit（需要先查看.gitmodules获取commit）
# 查看需要的commit：
type .gitmodules | findstr esp_wifi

# 然后克隆：
git clone https://github.com/espressif/esp32-wifi-lib.git components\esp_wifi\lib
cd components\esp_wifi\lib
git checkout <commit-hash>  # 从.gitmodules文件中找到的commit hash
```

**方法4：如果以上都不行，清理所有子模块配置后重新初始化**
```bash
cd C:\Espressif\frameworks\esp-idf-v5.4

# 清理所有子模块配置
git submodule deinit -f --all

# 删除所有.git/modules配置
rmdir /s /q .git\modules

# 重新初始化所有子模块（需要较长时间）
git submodule update --init --recursive
```

**情况5：如果以上都不行**

- 如果只是缺少 esp32c6-bt-lib 或 esp32h2-bt-lib（这些是其他芯片的库），而你的项目使用的是ESP32-C3，可以暂时忽略这些错误
- 但 **esp-mqtt 和 esp_wifi/lib 是必需的**，必须修复才能编译成功
- 如果持续失败，考虑重新安装ESP-IDF

#### 芯片类型不匹配错误

**错误信息：**
```
A fatal error occurred: This chip is ESP32-C3, not ESP32. Wrong --chip argument?
```

**原因：**
- 项目配置的目标芯片与硬件不匹配
- 需要确保项目配置的芯片类型与实际硬件一致

**解决方法：**

**方案1：确认硬件是ESP32-C3（推荐）**

确保项目配置为ESP32-C3：

**方法A：检查并清除环境变量**

```bash
# 1. 先检查当前环境变量（看看是什么值）
# Windows CMD:
echo %IDF_TARGET%
# PowerShell:
echo $env:IDF_TARGET

# 2. 清除环境变量
# Windows CMD:
set IDF_TARGET=
# PowerShell:
$env:IDF_TARGET = ""

# 3. 重新设置目标芯片
idf.py set-target esp32c3
```

**方法B：如果方法A不行，可能是ESP-IDF Extension自动设置的**

ESP-IDF Extension的终端可能会自动设置环境变量。可以尝试：

```bash
# 1. 删除旧的sdkconfig文件（这会强制重新生成）
del sdkconfig
del sdkconfig.old

# 2. 显式设置环境变量为esp32c3
# Windows CMD:
set IDF_TARGET=esp32c3
# PowerShell:
$env:IDF_TARGET = "esp32c3"

# 3. 设置目标芯片
idf.py set-target esp32c3
```

**方法C：如果还是不行，使用强制方式**

```bash
# 1. 删除所有配置文件
del sdkconfig
del sdkconfig.old
rmdir /s /q build

# 2. 在命令中直接指定目标（绕过环境变量检查）
idf.py -DIDF_TARGET=esp32c3 set-target esp32c3

# 或者直接编辑sdkconfig文件，将CONFIG_IDF_TARGET改为esp32c3
```

**完成设置后，验证目标芯片是否设置成功：**

```bash
# 方法1：查看sdkconfig文件（最可靠）
type sdkconfig | findstr CONFIG_IDF_TARGET

# 应该看到：
# CONFIG_IDF_TARGET="esp32c3"
# CONFIG_IDF_TARGET_ESP32C3=y

# 方法2：使用idf.py命令查看
idf.py show_efuse_table  # 这会显示当前配置的目标芯片信息
```

**注意：**
- `echo %IDF_TARGET%` 显示 `%IDF_TARGET%` 是正常的，说明环境变量未设置
- **环境变量不是必需的**，ESP-IDF主要通过 `sdkconfig` 文件来确定目标芯片
- 只要 `sdkconfig` 文件中的 `CONFIG_IDF_TARGET="esp32c3"` 设置正确，就可以正常编译

**然后进行编译和烧录：**

```bash
# 清理并重新编译
idf.py fullclean
idf.py build

# 重新烧录
idf.py -p COM3 flash monitor
```

**ESP32-C3 芯片特性：**
- **ESP32-C3**：单核，RISC-V架构，成本更低，功耗更低
- 支持WiFi和蓝牙5.0
- 适合IoT应用和低功耗场景

**注意：** 本项目已针对ESP32-C3进行优化，代码完全兼容。

#### 其他编译错误
- 确认ESP-IDF环境已正确配置
- 运行 `idf.py fullclean` 清理后重新编译
- 检查CMakeLists.txt配置是否正确
- 确认已运行 `idf.py set-target esp32c3` 设置目标芯片

## 调试方法

### 方法一：串口日志调试（推荐，最简单）

使用 `ESP_LOGI`、`ESP_LOGE` 等宏输出日志，然后通过串口监控查看：

```bash
# 查看日志输出
idf.py -p COM3 monitor
```

在代码中添加日志：
```c
ESP_LOGI(TAG, "WiFi连接状态: %d", status);
ESP_LOGE(TAG, "错误信息: %s", error_msg);
```

### 方法二：VS Code 断点调试（需要硬件调试器）

1. 连接 JTAG 调试器（如 ESP-Prog）
2. 按 `F5` 启动调试
3. 设置断点进行调试

**详细调试指南：** 查看 `调试指南.md` 文件

## 关于 Python 开发

### 当前项目使用 C 语言的原因

**ESP-IDF 框架：**
- ESP32-C3 的官方开发框架是 **ESP-IDF**，使用 **C/C++** 语言
- 这是最底层、性能最好、功能最全的开发方式
- 可以完全控制硬件，访问所有 ESP32-C3 功能

### 可以使用 Python 吗？

**可以，但需要 MicroPython：**

1. **MicroPython 方式：**
   - 使用 MicroPython 固件（不是 ESP-IDF）
   - 可以用 Python 编写代码
   - 但功能受限，性能较低
   - 需要重新烧录 MicroPython 固件

2. **混合方式：**
   - 在 ESP-IDF 项目中嵌入 MicroPython
   - 部分功能用 C，部分用 Python
   - 配置复杂，不推荐新手

### 推荐方案

**对于你的项目（WiFi + HTTP）：**
- ✅ **继续使用 C 语言（ESP-IDF）** - 推荐
  - 功能完整，性能好
  - 官方支持，文档齐全
  - 你的代码已经写好了（ESP32-C3兼容）

- ⚠️ **如果想用 Python：**
  - 需要切换到 MicroPython 框架
  - 需要重写所有代码
  - 功能可能受限

**总结：** 你的项目已经用 C 语言写好了，而且功能完整，建议继续使用 C 语言。如果只是想调试更方便，使用串口日志调试就足够了。

## ESP-IDF 项目模板说明

### 模板类型和开发语言

ESP-IDF Extension 提供了多种项目模板，所有模板都基于 **ESP-IDF 框架**，主要使用 **C/C++** 语言开发，支持ESP32-C3：

| 模板名称 | 开发语言 | 说明 | 适用场景 |
|---------|---------|------|---------|
| **template-app** | C | 最基础的项目模板，包含最小化的项目结构 | ✅ **推荐新手使用**，适合学习ESP-IDF基础 |
| **fibonacci-app** | C | 演示斐波那契数列计算的示例应用 | ✅ **推荐用于简单demo**，包含完整示例代码 |
| **arduino-as-component** | C++ | 允许在ESP-IDF项目中使用Arduino库的模板 | 适合熟悉Arduino的开发者，需要混合使用Arduino库 |
| **unity-app** | C | 包含Unity测试框架的项目模板 | 适合需要编写单元测试的项目 |

### 模板选择建议

#### 🎯 简单Demo推荐选择

**对于初学者和简单demo，推荐选择以下模板：**

1. **fibonacci-app** ⭐⭐⭐（最推荐）
   - ✅ 包含完整的示例代码，可以直接运行
   - ✅ 代码结构清晰，易于理解
   - ✅ 演示了ESP-IDF的基本用法
   - ✅ 适合快速上手和学习

2. **template-app** ⭐⭐
   - ✅ 最简洁的项目结构
   - ✅ 适合从零开始编写自己的代码
   - ⚠️ 需要自己实现所有功能

#### 其他模板使用场景

- **arduino-as-component**：如果你之前使用过Arduino，想继续使用Arduino库，可以选择这个模板
- **unity-app**：如果你需要编写单元测试，或者想学习ESP-IDF的测试框架，可以选择这个模板

### 模板语言说明

**重要提示：**
- 所有ESP-IDF模板都使用 **C/C++** 语言
- ESP-IDF是ESP32-C3的官方开发框架，基于C/C++，不是Python或JavaScript
- 如果你需要Python开发，需要使用 **MicroPython** 框架（与ESP-IDF不同）

### 创建新项目后的步骤

1. 选择模板后，点击 "Create project using template"
2. 选择项目保存位置
3. 项目创建后，运行 `idf.py set-target esp32c3` 设置目标芯片
4. 修改 `main/main.c` 或 `main/main.cpp` 编写你的代码
5. 使用 `idf.py build` 编译项目

## 参考资料

- [ESP-IDF 编程指南（ESP32-C3）](https://docs.espressif.com/projects/esp-idf/zh_CN/latest/esp32c3/)
- [ESP32-C3 WiFi API](https://docs.espressif.com/projects/esp-idf/zh_CN/latest/esp32c3/api-reference/network/esp_wifi.html)
- [ESP32-C3 HTTP Client](https://docs.espressif.com/projects/esp-idf/zh_CN/latest/esp32c3/api-reference/protocols/esp_http_client.html)
- [ESP-IDF 示例](https://github.com/espressif/esp-idf/tree/master/examples)
- [MicroPython for ESP32-C3](https://docs.micropython.org/en/latest/esp32c3/quickref.html) - 如果想用 Python 开发

## 注意事项

1. 首次安装ESP-IDF可能需要较长时间，请耐心等待
2. 确保Python版本为3.8或更高
3. 串口号可能因设备而异，使用设备管理器查看
4. 如果遇到权限问题，可能需要以管理员身份运行VS Code

