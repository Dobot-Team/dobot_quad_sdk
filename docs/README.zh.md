# Dobot Quad SDK 文档

本目录包含 Dobot Quad SDK 的官方文档，使用 MkDocs + Material 构建，中英文双语。

## 本地预览

直接打开 `docs/site/index.html` 查看。

## 自行构建

在 `docs/` 目录执行：

```bash
pip install -r requirements.docs.txt
mkdocs serve
```

访问 http://127.0.0.1:8000 预览。

构建静态文件：

```bash
python build_local.py
```

结果位于 `docs/site/`。

## 参考资料

- [MkDocs 官方文档](https://www.mkdocs.org/)
