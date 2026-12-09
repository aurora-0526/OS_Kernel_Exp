// signal_blocker_task.c
#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/sched/signal.h>
#include <linux/string.h>
#include <linux/signal.h>

#define TARGET_PROC_NAME "malware"   // 要忽略信号的进程
#define BLOCKED_SIG SIGINT            // 要忽略的信号

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Your Name");
MODULE_DESCRIPTION("任务：让指定进程忽略特定信号");

// 保存原来的信号处理器
static struct k_sigaction old_action;

static int __init signal_blocker_init(void)
{
    struct task_struct *task;

    pr_info("signal_blocker_task: 模块加载\n");

    // 遍历所有进程
    for_each_process(task) {
        if (strcmp(task->comm, TARGET_PROC_NAME) == 0) {

            pr_info("signal_blocker_task: 找到目标进程, PID=%d\n", task->pid);

            rcu_read_lock();
            task_lock(task);

            // TODO: 保存原来的 handler 到 old_action
            old_action = task->sighand->action[BLOCKED_SIG - 1];
            // TODO: 设置 task 的 BLOCKED_SIG 信号处理为忽略(SIG_IGN)
            //设置处理函数为忽略
            task->sighand->action[BLOCKED_SIG - 1].sa.sa_handler = SIG_IGN;
            // 注意要清空 sa_mask 并设置 sa_flags = 0
            //sa_mask:在执行这个信号处理函数时需要屏蔽的其他信号
            //清空sa_mask，把所有位都置0
            sigemptyset(&task->sighand->action[BLOCKED_SIG - 1].sa.sa_mask);
            //sa_flags:信号处理函数的标志位
            task->sighand->action[BLOCKED_SIG - 1].sa.sa_flags = 0;

            task_unlock(task);
            rcu_read_unlock();
            break;
        }
    }

    return 0;
}

static void __exit signal_blocker_exit(void)
{
    struct task_struct *task;

    pr_info("signal_blocker_task: 模块卸载\n");

    for_each_process(task) {
        if (strcmp(task->comm, TARGET_PROC_NAME) == 0) {

            rcu_read_lock();
            task_lock(task);

            // TODO: 恢复 task 的 BLOCKED_SIG 信号处理为 old_action
            task->sighand->action[BLOCKED_SIG - 1] = old_action;

            task_unlock(task);
            rcu_read_unlock();
        }
    }
}

module_init(signal_blocker_init);
module_exit(signal_blocker_exit);
