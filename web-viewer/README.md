# ACM 算法知识库 (web-viewer)

基于本地模板库构建的离线知识库 Web 应用，四大模块：

| 模块 | 功能 |
|------|------|
| **模板浏览** | 全文搜索（FlexSearch + 中文 n-gram 语义检索）、标签/分类筛选、代码高亮与复制、相关模板推荐、键盘导航 |
| **AI 问答** | 检索增强生成 (RAG)：本地语义检索 -> 相关模板 -> 本地大模型 (Ollama) 生成回答，带来源引用 |
| **知识图谱** | D3.js 力导向图：模板/概念/分类/比赛题四类节点与五种关系，交互式探索 |
| **Wiki 文档** | 自动生成总览、复杂度对比表、算法对比卡片、学习路径、比赛复盘 |

> **完整使用文档见 [USAGE.md](USAGE.md)**

## 使用方法

### 双击即用（不含 AI 问答）

```bash
# 1. 构建数据（把 .cpp/.md 解析为 kb-data.js）
python build/build-kb.py

# 2. 双击打开
web-viewer/index.html
```

无需任何服务器，纯离线可用。

### 启用 AI 问答（需要 Ollama）

```bash
# 1. 安装并启动 Ollama
ollama serve

# 2. 拉取模型（中文效果好）
ollama pull qwen2.5:7b      # 或任意本地大模型
ollama pull bge-m3          # 语义嵌入模型（可选，不装则用本地 n-gram 检索）

# 3. 关键：允许 file:// 页面访问（浏览器 CORS）
#    Windows: 设置环境变量后重启 Ollama
setx OLLAMA_ORIGINS "*"
#    然后重启 Ollama

# 4. 重新构建（可选，生成高质量嵌入）
python build/build-kb.py --embed
```

### 重新构建

模板库有任何更新后重新构建：

```bash
cd build
python build-kb.py            # 常规构建
python build-kb.py --verbose  # 显示每个文件的解析结果
python build-kb.py --embed    # 含 Ollama 向量嵌入（可选）
```

## 文件结构

```
web-viewer/
├── index.html            ← 主页面 (4 标签页)
├── kb-data.js            ← 构建生成的数据（模板/概念/题目/图谱）
├── kb-data.json          ← 同上（JSON 格式，供调试）
├── css/kb.css            ← 全部样式
├── js/
│   ├── kb-core.js        ← 数据加载 / 状态 / 事件 / 快捷键
│   ├── kb-search.js      ← FlexSearch 全文搜索 + 本地 n-gram 语义向量
│   ├── kb-browser.js     ← 模板浏览模块
│   ├── kb-qa.js          ← AI 问答模块 (RAG)
│   ├── kb-graph.js       ← 知识图谱模块 (D3.js)
│   ├── kb-wiki.js        ← Wiki 文档模块
│   └── highlight.js      ← C++ 语法高亮
└── lib/                  ← 第三方库 (flexsearch, d3)
```

## 快捷键

| 键 | 功能 |
|----|------|
| `/` | 聚焦搜索框 |
| `j` / `k` | 在模板卡片间移动 |
| `Enter` | 展开聚焦的卡片 |
| `Esc` | 清除筛选/搜索 |
| `Ctrl+K` | 聚焦搜索框 |
