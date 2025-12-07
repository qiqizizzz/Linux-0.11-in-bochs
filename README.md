# Linux-0.11-in-bochs
Linux 0.11 in bochs

> 记录一下配置linux 0.11以及bochs环境以及**12.1-12.6**的学习Linux 0.11内核之旅

- Ubuntu环境：32位 Ubuntu18.04.5 LTS
- 内核版本：5.4.0-150-generic
- bochs版本：Bochs x86 Emulator 2.6

## 1.配置bochs环境

[bochs安装配置](https://blog.csdn.net/lhl_blog/article/details/76785193?app_version=6.2.9&code=app_1562916241&csdn_share_tail=%7B%22type%22%3A%22blog%22%2C%22rType%22%3A%22article%22%2C%22rId%22%3A%2276785193%22%2C%22source%22%3A%22m0_62832651%22%7D&uLinkId=usr1mkqgl919blen&utm_source=app)

看的这个博主的教程，bochs版本是2012的。只需要安装完bochs即可。

## 2.配置Linux 0.11环境

下载`Linu-0.11-master`(与仓库里的文件夹同名)

源仓库：[Linu-0.11-master](https://github.com/yuan-xy/Linux-0.11)

> 现在这个仓库的`Linu-0.11-master`文件夹和上面这个源仓库的文件夹是一样的纯净版本

然后通过共享文件夹(如果是vm的环境的话)，将windows下载的文件夹中的这个压缩包在ubuntu上解压。

`右键虚拟机设置 -> 共享文件夹`

如果没有出现那个压缩包记得先挂载。

-- 也可以通过git命令直接下载这个文件，但是不太稳定。

**解压后**：

> 在`boot`、`fs`、`hdc`等同级目录下执行

在ubuntu上点开Linu-0.11-master文件夹，在文件目录下打开命令行make：

```lua
make
```

**注**：此后只要更改了linux 0.11内核里面的内核相关的文件就需要执行

```lua
make clean
make
```

## 3.配置文件`bochsrc`

> 在`boot`、`fs`、`hdc`等同级目录下执行

在目录下新建一个文件`bochsrc`，不要有`.txt`这种后缀。将下面内容复制粘贴上去。

```lua
# ------------------ BIOS 和 VGA ------------------
romimage: file=$BXSHARE/BIOS-bochs-latest
vgaromimage: file=$BXSHARE/VGABIOS-lgpl-latest

# ------------------ 内存 ------------------
megs: 16           # 模拟 16MB 内存

# ------------------ 显示 ------------------
display_library: sdl
# 如果在终端，可以改成 curses 模式：
# display_library: curses

# ------------------ 软盘 A ------------------
floppya: 1_44="Image", status=inserted

# ------------------ 硬盘 C ------------------
# 自动适配硬盘映像大小
ata0-master: type=disk, path="hdc-0.11.img", mode=flat

# ------------------ 启动顺序 ------------------
boot: a          # 先从软盘启动



# ------------------ 日志和时钟 ------------------
log: bochsout.txt
clock: sync=realtime, time0=local
```

## 4.执行bochs

在命令行执行

```lua
bochs -f bochsrc
或者直接
bochs
```

出现一个黑色的小窗口，如下图

<img src=".\img\bochs_empty.png" alt="bochs_empty" style="zoom: 50%;" />

在左侧命令行执行

```lua
c
```

如下图右边所示，出现`/usr/root #` 即配置成功

<img src=".\img\bochs_ok.png" alt="bochs_ok" style="zoom:50%;" />

然后就可以开始内核扩展之旅了 <3

下面为本人的记录：

## 5.扩展内核的其他操作

**1.将user的文件夹挂载到bochs打开后的linux 0.11程序中**

> 路径比较绝对，必要的时候需要修改

```lua
cd ~/Desktop/lab/Linux-0.11-master/Linux-0.11-master/ && sudo umount hdc 2>/dev/null; mkdir -p hdc; sudo mount -t minix -o loop,offset=512 hdc-0.11.img hdc; echo "复制文件..." && sudo cp user/test_page.c user/test_super.c hdc/usr/root/; echo "镜像中的文件：" && sudo ls -l hdc/usr/root/*.c; sudo umount hdc; echo "✅ 文件已复制！"
```

**2.在linux 0.11模拟环境下编译**

> 一定要在linux 0.11下编译文件，因为这个版本的gcc比较老，不能接受现在版本的gcc编译后的文件

```lua
gcc xx.c -o xx
```

**注意事项**：

- 测试文件中不能出现任何注释，如果出现了会编译不通过，英文和中文都不行。
- for循环中不要出现`int i=0`这种语法，老版本gcc无法识别。
- 有一些函数也用不了，到时候用的时候就知道了。

## 感想

配置环境配置了3天，相当于从0开始了。下次一定不要在环境配置完之前就改内核文件，如果还有下次的话。。。

--12.7 注
