// TODO: 简单的 System V 消息队列封装
#include "ipc_common.h"
#include <stdio.h>
#include <stdlib.h>
#include <sys/msg.h>

static int msqid = -1;

int msgqueue_init(key_t key){
    //创建/查找消息队列
    msqid = msgget(key, IPC_CREAT | 0666);
    if (msqid < 0) {
        perror("msgget");
        return -1;
    }
    return msqid;
}
int msgqueue_send(struct fuzz_task *t){
    //任务消息封装为fuzz_msg
    struct fuzz_msg msg;
    msg.mtype = t->mtype;
    msg.task = *t;
    if(msgsnd(msqid, &msg, sizeof(msg.task), 0) < 0){
        perror("msgsnd");
        return -1;
    }
    return 0;
}
int msgqueue_recv(struct fuzz_task *t, long mtype){
    struct fuzz_msg msg;
    msg.mtype = mtype;
    if(msgrcv(msqid, &msg, sizeof(msg.task), mtype, 0) < 0){
        perror("msgrcv");
        return -1;
    }
    *t = msg.task;
    return 0;
}
int msgqueue_cleanup(){
    if(msgctl(msqid, IPC_RMID, NULL) < 0){
        perror("msgctl");
        return -1;
    }
    return 0;
}