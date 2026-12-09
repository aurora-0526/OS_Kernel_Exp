// TODO: 共享内存 + SysV 信号量封装
#include "ipc_common.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/shm.h>
#include <sys/sem.h>

static int shmid = -1;
static int semid = -1;
static char * shmaddr = NULL;
static int sample_count = 0;

int shmsem_init(key_t shmkey, key_t semkey){
    //创建共享内存
    shmid = shmget(shmkey, MAX_SAMPLES * MAX_SAMPLE_SIZE, IPC_CREAT | 0666);
    if (shmid < 0) {
        perror("shmget");
        return -1;
    }
    shmaddr = shmat(shmid, NULL, 0);
    if (shmaddr == (char *)-1) {
        perror("shmat");
        return -1;
    }
    //创建信号量
    semid = semget(semkey, 1, IPC_CREAT | 0666);
    if (semid < 0) {
        perror("semget");
        return -1;
    }
    if (semctl(semid, 0, SETVAL, 1) < 0) {
        perror("semctl");
        return -1;
    }
    return 0;
}

int shm_write_sample(int idx, const char *buf, int len){
    if (idx < 0 || idx >= MAX_SAMPLES || len > MAX_SAMPLE_SIZE){
        return -1;
    }
    //等待信号量
    struct sembuf sb1 = {0, -1, 0}; // P操作
    struct sembuf sb2 = {0, 1, 0};  // V操作
    if(semop(semid, &sb1, 1)<0){
        perror("semop P");
        return -1;
    }
    //写入共享内存
    //每一个样本都留MAX_SAMPLE_SIZE大小，便于读
    memcpy(shmaddr + idx * MAX_SAMPLE_SIZE, buf, len);
    sample_count++;
    //释放信号量
    semop(semid, &sb2, 1);
    return 0;
}

int shm_read_sample(int idx, char *outbuf, int *outlen){
    if (idx < 0 || idx >= MAX_SAMPLES){
        return -1;
    }
    struct sembuf sb1 = {0, -1, 0};//P操作
    struct sembuf sb2 = {0, 1, 0};//V操作
    if(semop(semid, &sb1, 1)<0){
        perror("semop P");
        return -1;
    }
    //可以读，每次都读MAX_SAMPLE_SIZE大小，因为每一个sample都占的是MAX_SAMPLE_SIZE大小
    memcpy(outbuf, shmaddr + idx * MAX_SAMPLE_SIZE, MAX_SAMPLE_SIZE);
    *outlen = MAX_SAMPLE_SIZE;
    //释放信号量
    semop(semid, &sb2, 1);
    return 0;
}

int shm_get_count(){
    return sample_count;
}

int shmsem_cleanup(){
    //解除本进程的附着关系
    if(shmdt(shmaddr) < 0){
        perror("shmdt");
        return -1;
    }
    shmaddr = NULL;
    //销毁共享内存和信号量
    if (shmctl(shmid, IPC_RMID, NULL) < 0) {
        perror("shmctl");
        return -1;
    }
    if (semctl(semid, 0, IPC_RMID) < 0) {
        perror("semctl");
        return -1;
    }
    return 0;
}