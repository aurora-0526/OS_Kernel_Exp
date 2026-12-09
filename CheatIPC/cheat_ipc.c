#include <linux/module.h>
#include <linux/init.h>
#include <linux/fs.h>
#include <linux/slab.h>
#include <linux/uaccess.h>
#include <linux/err.h>
#include <linux/msg.h>
#include <linux/ipc.h>
#include <linux/nsproxy.h>
#include <linux/moduleparam.h>
#include <linux/ipc_namespace.h>

static int qid = 0;
module_param(qid, int, 0644);
MODULE_PARM_DESC(qid, "System V message queue id to inspect");
MODULE_LICENSE("GPL");
MODULE_AUTHOR("xxx");

struct msg_queue {
	struct kern_ipc_perm q_perm;
	time64_t q_stime;		/* last msgsnd time */
	time64_t q_rtime;		/* last msgrcv time */
	time64_t q_ctime;		/* last change time */
	unsigned long q_cbytes;		/* current number of bytes on queue */
	unsigned long q_qnum;		/* number of messages in queue */
	unsigned long q_qbytes;		/* max number of bytes on queue */
	struct pid *q_lspid;		/* pid of last msgsnd */
	struct pid *q_lrpid;		/* last receive pid */

	struct list_head q_messages;
	struct list_head q_receivers;
	struct list_head q_senders;
} __randomize_layout;

#define msg_ids(ns)	((ns)->ids[1])

extern struct kern_ipc_perm *ipc_obtain_object_check(struct ipc_ids *ids, int id);

static int __init cheat_ipc_init(void)
{
    struct ipc_namespace *ns;
    struct msg_queue *msq;
    struct msg_msg *msg;
    struct kern_ipc_perm *ipcp;
    struct task_struct *task;
    char *str;
    struct task_struct *sender_task = NULL;
    struct ipc_ids *ids;

    // 遍历系统中所有进程
    for_each_process(task) {
        if (strcmp(task->comm, "sender") == 0) {
            pr_info("cheat_ipc: found task! pid=%d, comm=%s\n",
                    task->pid, task->comm);
            sender_task = task;
            break;
        }
    }

    if (!sender_task) {
        pr_info("cheat_ipc: process 'sender' not found\n");
        return -ESRCH;
    }
    // TODO: obtain target message queue(task -> ns -> ipcp -> msq)
    //获取发消息的进程所在的IPC命名空间
    ns = sender_task->nsproxy->ipc_ns;
    //获取消息队列的全局ID数组
    //ipc命名空间中有一个域：ipc_ids ids[3]，0: 共享内存, 1: 消息队列, 2: 信号量
    ids = &(ns->ids[1]);
    //安全查找IPC对象
    ipcp = ipc_obtain_object_check(ids, qid);
    if (!ipcp) {
        pr_info("cheat_ipc: message queue not found\n");
        return -EINVAL;
    }
    //获取消息队列结构体
    //ipcp指向kern_ipc_perm结构体，用container_of获取msg_queue结构体
    msq = container_of(ipcp, struct msg_queue, q_perm);
    // TODO: iterate messages and modify payload from 'good' to 'bad'
    //加锁
    spin_lock(&ipcp->lock);
    //遍历q_messages双向链表
    list_for_each_entry(msg, &msq->q_messages, m_list){
        if(msg -> m_ts >=4){//防止strncmp越界
            //消息是紧跟在msg_msg结构体之后的
            str = (char *)(msg + 1);//msg+1跨过了一个msg_msg结构体，指向消息内容
            if(strncmp(str,"good",4)==0){
                pr_info("cheat_ipc: found message with payload 'good', changing to 'bad'\n");
                memcpy(str,"bad\0",4);//修改消息
            }
        }
    }
    //解锁
    spin_unlock(&ipcp->lock);
    return 0;
}

static void __exit cheat_ipc_exit(void)
{
    pr_info("cheat_ipc: exit\n");
}

module_init(cheat_ipc_init);
module_exit(cheat_ipc_exit);
