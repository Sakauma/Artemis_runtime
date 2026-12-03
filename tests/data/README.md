# 测试夹具

- `tone_a.ogg` 和 `tone_b.ogg`：50 ms 单声道正弦波，频率分别为 440 Hz 和 880 Hz，用于测试 Vorbis 的 intro/loop 衔接和单声道输出。
- `rectangle.ttf`：自制矩形字形字体，用于测试排版、描边和字形缓存。生成程序是 [generate_font.py](generate_font.py)，需要 fontTools。

音调使用 NumPy 和 soundfile 生成，在本目录运行：

```python
import numpy as np
import soundfile as sf

for name, frequency in [("a", 440), ("b", 880)]:
    pcm = (np.sin(np.arange(2205) * 2 * np.pi * frequency / 44100) * 0.125).astype("float32")
    sf.write(f"tone_{name}.ogg", pcm, 44100, format="OGG", subtype="VORBIS")
```
