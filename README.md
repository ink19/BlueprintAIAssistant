# Blueprint AI Assistant (UE5 Editor Plugin)

将 UE5 蓝图序列化为 LLM 友好的文本，并通过编辑器内置的对话框与任意兼容 OpenAI Chat Completions 协议的大模型进行对话。

## 功能

- **蓝图 -> Markdown 序列化**：解析 `UBlueprint` 资产，导出为结构化文本（包含变量、函数、宏、事件图、节点、引脚、连接、注释、默认值），方便直接喂给 LLM。
- **编辑器内置对话框**：基于 Slate 的可停靠面板，支持多轮对话、清空、取消、状态提示。
- **一键导入当前蓝图**：把当前打开的蓝图序列化后追加到输入框。
- **Content Browser 右键菜单**：在任意蓝图资产上右键 -> `Send to Blueprint AI Assistant`，自动打开对话窗口并导入。
- **可配置的 API**：`Project Settings -> Plugins -> Blueprint AI Assistant` 下可设置：
  - API URL（默认 `https://api.openai.com/v1/chat/completions`）
  - API Token（Bearer，不会在 UI 中明文回显）
  - Model（如 `gpt-4o-mini`、`gpt-4o`、`deepseek-chat`、`qwen-max` 等任意兼容模型）
  - Temperature / MaxTokens / Timeout
  - 系统提示词（System Prompt）
  - 是否包含节点位置 / 引脚默认值

## 安装

1. 把 `BlueprintAIAssistant/` 整个目录复制到你的 UE5 项目的 `Plugins/` 目录下：
   ```
   <YourProject>/
     Plugins/
       BlueprintAIAssistant/
         BlueprintAIAssistant.uplugin
         Source/
         ...
   ```
2. 重新生成项目文件（Right-click `.uproject` -> *Generate Visual Studio project files*）。
3. 编译并启动编辑器。
4. 打开 `Edit -> Plugins`，确认 **Blueprint AI Assistant** 已启用。

> 该插件依赖编辑器，**不能**用于打包后的运行时（仅 `Editor` 模块）。

## 使用

1. 通过以下任一方式打开聊天窗口：
   - 主菜单 **Tools -> Blueprint AI Assistant -> Blueprint AI Assistant**
   - 关卡编辑器工具栏上的 *Blueprint AI Assistant* 按钮
   - 在 Content Browser 选中任意蓝图，右键 *Send to Blueprint AI Assistant*
2. 第一次使用前，点击窗口右上角 **Settings...**，配置：
   - **API Endpoint URL**
   - **API Token**
   - **Model**
3. 在输入框中描述你的问题，或点击 **Import Current Blueprint** 把当前打开的蓝图自动序列化到输入框，然后点击 **Send**。

## 输出格式样例

```
# Blueprint: BP_PlayerCharacter
- Parent Class: `Character`
- Path: `/Game/Characters/BP_PlayerCharacter.BP_PlayerCharacter`

## Variables

| Name | Type | Default | Tooltip |
|---|---|---|---|
| MoveSpeed | float | 600.0 | Movement speed in cm/s |

## Event Graphs

### Graph: `EventGraph`

#### Nodes

- **[N_a1b2c3d4] Event BeginPlay**  _(K2Node_Event)_
    - [Out] `then` : exec
- **[N_e5f6a7b8] Print String**  _(K2Node_CallFunction)_
    - [In]  `exec` : exec
    - [In]  `In String` : string = `Hello`
    - [Out] `then` : exec

#### Connections

- `N_a1b2c3d4.then` -> `N_e5f6a7b8.exec`
```

## 兼容的服务

- **OpenAI**：URL 设为 `https://api.openai.com/v1/chat/completions`
- **Azure OpenAI**：URL 设为 `https://<resource>.openai.azure.com/openai/deployments/<deployment>/chat/completions?api-version=...`
- **DeepSeek**：URL 设为 `https://api.deepseek.com/v1/chat/completions`，Model 用 `deepseek-chat`
- **本地 Ollama**：URL 设为 `http://localhost:11434/v1/chat/completions`，Token 留空
- **任意 OpenAI 兼容网关**（如 OneAPI、LiteLLM、vLLM OpenAI Server）

## 目录结构

```
BlueprintAIAssistant/
├── BlueprintAIAssistant.uplugin
├── Config/
│   └── FilterPlugin.ini
├── Resources/
└── Source/
    └── BlueprintAIAssistantEditor/
        ├── BlueprintAIAssistantEditor.Build.cs
        ├── Public/
        │   ├── AIChatClient.h
        │   ├── BlueprintAIAssistantCommands.h
        │   ├── BlueprintAIAssistantEditor.h
        │   ├── BlueprintAIAssistantSettings.h
        │   ├── BlueprintAIAssistantStyle.h
        │   ├── BlueprintToTextConverter.h
        │   └── SAIChatWindow.h
        └── Private/
            ├── AIChatClient.cpp
            ├── BlueprintAIAssistantCommands.cpp
            ├── BlueprintAIAssistantEditor.cpp
            ├── BlueprintAIAssistantSettings.cpp
            ├── BlueprintAIAssistantStyle.cpp
            ├── BlueprintToTextConverter.cpp
            └── SAIChatWindow.cpp
```

## 许可

本仓库示例代码以 MIT 许可发布，可自行修改和扩展。

## 已知限制

- 当前没有实现 SSE / 流式响应，回复一次性返回。
- 蓝图反向应用（让 AI 直接修改图）尚未实现，AI 会以文字形式描述修改步骤，由开发者手工应用。
- Asset 右键菜单 / 工具栏图标使用了引擎自带的占位 PNG，可在 `Resources/` 中放入自定义 `Icon128.png` 替换。
