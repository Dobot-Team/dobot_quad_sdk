# Dobot Quad SDK Documentation

This directory contains the official documentation for the Dobot Quad SDK,
built with MkDocs + Material, in Chinese and English.

## Local preview

Open `docs/site/index.html` directly in a browser.

## Build from source

Run from this `docs/` directory:

```bash
pip install -r requirements.docs.txt
mkdocs serve
```

Visit http://127.0.0.1:8000.

Build static files:

```bash
python build_local.py
```

Output is written to `docs/site/`.

## References

- [MkDocs Documentation](https://www.mkdocs.org/)
