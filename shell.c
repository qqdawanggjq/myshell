#include<stdio.h>//fgets,perror,fflush
#include<string.h>//字符串操作
#include<unistd.h>//fork()创建子进程,execvp()执行新程序，替换进程中的旧程序
#include<sys/wait.h>//waitpid()可以指定等待哪一个子进程，wait只能等待任意一个子进程
#include<stdlib.h>//getenv,setenv
void my_cd(char * cmd[],int n)
{
    char old[4096];
    char new[4096];
    char * path;
    if(n>2)
    {
        fprintf(stderr,"cd:参数过多\n");
        return;
    }
    
}
int main()
{
    char str[1024];//存放一整行
    char * cmd[100];//存放命令
    while(1)//无限循环，让shell不断接受命令
    {
        printf("myshell$");
        fflush(stdout);//一般缓冲区要满一行或换行符或程序结束才会输出，fflush让立即输出缓冲区内容，且不换行
        if(fgets(str,sizeof(str),stdin)==NULL)//输入一整行，包括换行符
        {
            break;
        }
        char * p=strtok(str," \t\n");//第一次切割，第一部分保存在p里
        int n=0;//记录保存了多少个命令
        while(p!=NULL&&n<99)//切割完最后p为NULL
        {
            cmd[n]=p;
            n++;
            p=strtok(NULL," \t\n");//后面的切割参数用NULL即可
        }
        if(p!=NULL)//说明数组满了还没切割完
        {
            printf("参数过多\n");
            continue;
        }
        cmd[n]=NULL;//让execvp知道参数在哪里停止
        if(n==0)//命令为空
        {
            continue;
        }
        //先判断n==0,如果cmd[0]=NULL,strcmp("exit",NULL)非法操作
        if(strcmp("exit",cmd[0])==0)
        {
            break;//退出shell
        }
        if(strcmp("cd",cmd[0])==0)//如果是cd,不能在子进程里进行
        {
            my_cd(cmd,n);
            continue;//已执行，无需创建子进程
        }
        pid_t pid=fork();//创建子进程
        if(pid==-1)
        {
            perror("fork");
            continue;
        }
        else if(pid==0)//子进程
        {
            execvp(cmd[0],cmd);//切换到cmd[0]里的程序，并把所有参数传入
            perror("execvp");
            _exit(1);//直接结束进程，不会输出缓存区里的输出
        }
        else//父进程
        {
            if(waitpid(pid,NULL,0)==-1)//阻塞等待子进程
            {
                perror("waitpid");
            }
        }
    }
    return 0;
}