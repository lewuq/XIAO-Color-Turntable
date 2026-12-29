# Paper records · 插画唱片

[English](../README.md) · [简体中文](../README.zh-CN.md) · [A4 PDF](Color-Records-A4.pdf)

[![15 records](gallery.png)](Color-Records-A4.pdf)

Start at 8 RPM and a 42 mm reading radius. Slower speeds give small patches more time under the sensor. The presets below are suggestions. Select them on the console before playback.

建议先设为 8 RPM，读色半径约 42 mm。细节较多的画面可降低转速。下表是推荐搭配，播放前在网页上选择预设。

| SVG | Title | 唱片 | Suggested preset · 推荐音色 | A4 |
|---|---|---|---|---|
| [01](svg/01.svg) | Tidal Moon | 潮汐月 | Air · 空灵 | 1 |
| [02](svg/02.svg) | Wildflower Radio | 晚风花田 | Pop · 流行 | 1 |
| [03](svg/03.svg) | First Light | 蓝山日出 | Classical · 古典 | 2 |
| [04](svg/04.svg) | Citrus FM | 柑橘电台 | Hip-hop · 嘻哈 | 2 |
| [05](svg/05.svg) | Meteor Mail | 流星邮局 | Western · 欧美 | 3 |
| [06](svg/06.svg) | Lily Pond | 睡莲池 | R&B · R&B | 3 |
| [07](svg/07.svg) | Candy Orbit | 糖果星球 | Music Box · 八音盒 | 4 |
| [08](svg/08.svg) | Coral Club | 海底漫游 | Air · 空灵 | 4 |
| [09](svg/09.svg) | Sunset Drive | 落日公路 | Western · 欧美 | 5 |
| [10](svg/10.svg) | Paper Pinwheel | 纸风车 | Pop · 流行 | 5 |
| [11](svg/11.svg) | Neon Rain | 雨夜霓虹 | R&B · R&B | 6 |
| [12](svg/12.svg) | Firebird | 火鸟之舞 | Hip-hop · 嘻哈 | 6 |
| [13](svg/13.svg) | Rose Window | 琉璃花窗 | Classical · 古典 | 7 |
| [14](svg/14.svg) | Aurora | 雪山极光 | Air · 空灵 | 7 |
| [15](svg/15.svg) | Tiny Forest | 蘑菇森林 | Music Box · 八音盒 | 8 |

## Print · 打印

Print on A4, actual size, with scaling disabled. Check the 50 mm line. Each printed circle is 120 mm across with a 7.2 mm center hole. Use the last sheet for white balance and color tests.

A4 彩印选择实际大小，关闭自适应缩放。先量 50 mm 标尺，再裁切外径 120 mm 和中孔 7.2 mm。第 8 页附白平衡区和七色校准卡。建议用哑光纸，换纸张、光源或读头高度后重新校准。

## Regenerate · 重新生成

Install Python packages `reportlab` and `resvg-py`. Run `python discs/generate.py` from the repository root. On systems without Microsoft YaHei, set `CJK_FONT` to the path of a compatible Chinese TrueType font for embedded labels.
