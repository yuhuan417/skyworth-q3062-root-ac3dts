# 原厂 libadecoder 参考库

本目录默认不包含 `.so` 文件。在修改目标盒子之前，先从目标盒子备份原厂库：

```bash
adb pull /system/lib/libadecoder.so reference/libadecoder.stock.so
```

预期 MD5：

```text
022b61b61250f7f7625d2ee9ed2473e3
```

该文件只用于同指纹盒子的核对或紧急恢复。本仓库不分发它；不要从来源不明的固件中取用。不要把 `.so` 提交到仓库。
