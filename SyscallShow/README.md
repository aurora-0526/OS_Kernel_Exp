# SyscallShow

* 添加一个内核模块，加载模块时打印内核中所有系统调用。

## 实验运行

* 启动qemu运行编译好的内核。

```bash
./run v6.0 i386 buster 
```

* 用户为user，无密码。

```bash
kernel login: user
```

> 接下来的操作都在客户机中。

* 拷贝实验目录到客户机本地。

```bash
cp -r /tmp/share/practice_kern/SyscallShow .
cd SyscallShow
```

* 加载内核模块syscall_show。

```bash
make load
```

## 实验要求

1. 打印系统调用的地址。
2. 打印系统调用的符号名称。

``` bash
user@kernel:~/SyscallShow$ make load
sudo insmod syscall_show.ko
[   65.164571] syscall_show: loading out-of-tree module taints kernel.
[   65.200411] syscall_show: module init
[   65.328787] syscall_show: sys_call_table at 21f708b3
[   65.329587] syscall[  0] = a4d7b572 -> __do_sys_restart_syscall+0x0/0x20
[   65.329587] syscall[  1] = a6a0a0df -> __ia32_sys_exit+0x0/0x10
[   65.334123] syscall[  2] = 7349d703 -> __do_sys_fork+0x0/0x50
[   65.336288] syscall[  3] = a8c56afc -> __ia32_sys_read+0x0/0x20
[   65.338348] syscall[  4] = 0b590d8b -> __ia32_sys_write+0x0/0x20
[   65.340580] syscall[  5] = 8d00bd53 -> __ia32_sys_open+0x0/0xb0
[   65.343995] syscall[  6] = 783ed756 -> __ia32_sys_close+0x0/0x40
[   65.345977] syscall[  7] = 8e24dfe3 -> __ia32_sys_waitpid+0x0/0x20
[   65.346679] syscall[  8] = 4b0457b1 -> __ia32_sys_creat+0x0/0x70
[   65.353941] syscall[  9] = c6aef8c2 -> __ia32_sys_link+0x0/0x50
...
```