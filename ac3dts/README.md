# 自备的 Zidoo H6 Pro v1.0.11 库

本目录默认不包含闭源 `.so` 文件。请从你自己合法持有的 Zidoo H6 Pro v1.0.11 固件/OTA 中提取，或从一个已安装该套库的同款盒子上通过 `adb pull` 取得，并放在本目录下：

```text
libadecoder.so    MD5 b09b1c4970db8390dcb8d846e1a17840
libaw_axxdec.so   MD5 29689af3668a0a948d0ba20fd996bf6d
libaw_dxxdec.so   MD5 c98a0e413b49f6e53b58cdbf41b46fd4
```

不要使用 Zidoo v1.0.39 的 `libadecoder.so`。不要把这些 `.so` 提交到本仓库；`.gitignore` 已经忽略它们。
