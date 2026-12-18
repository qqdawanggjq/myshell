#include<stdio.h>//fgets,perror,fflush
#include<string.h>//字符串操作
#include<unistd.h>//fork()创建子进程,execvp()执行新程序，替换进程中的旧程序
#include<sys/wait.h>//waitpid()可以指定等待哪一个子进程，wait只能等待任意一个子进程
#include<stdlib.h>//getenv,setenv
#include<fcntl.h>
void my_cd(char * cmd[],int n)
{
    char old[4096];//保存旧路径
    char new[4096];//保存新路径
    char * path;//指向想要进入的目录
    if(n>2)//cd最多俩个
    {
        fprintf(stderr,"cd:参数过多\n");
        return;
    }
    if(cmd[1]==NULL||strcmp("~",cmd[1])==0)//只有cd就是进入家目录
    {
        path=getenv("HOME");//getenv：获取环境变量
    }
    else if(strcmp("-",cmd[1])==0)
    {
        path=getenv("OLDPWD");
    }
    else
    {
        path=cmd[1];
    }
    if(path==NULL)
    {
        fprintf(stderr,"cd:目标目录未设置\n");//stderr:标准错误
    }
    if(getcwd(old,sizeof(old))==NULL)//保存切换之前的目录
    {
        perror("getcwd");
        return;
    }
    if(chdir(path)==-1)//切换目录
    {
        perror("cd");
        return;
    }
    if(getcwd(new,sizeof(new))==NULL)//保存切换之后的目录
    {
        perror("getcwd");
        return;
    }
    if(setenv("OLDPWD",old,1)==-1)//设置切换之前的目录
    {
        perror("setenv");
    }
    if(setenv("PWD",new,1)==-1)//设置切换之后的目录
    {
        perror("setenv");
    }
    if(cmd[1]!=NULL&&strcmp("-",cmd[1])==0)//如果是cd -，需要打印切换后目录
    {
        printf("%s\n",new);
    }
}
int is_redir(char * s)
{
    return strcmp(s,"<")==0||strcmp(s,">")==0||strcmp(s,">>")==0;
}
int my_redir(char * cmd[],int n)
{
    for(int i=0;i<n;i++)
    {
        if(is_redir(cmd[i]))
        {
            if(i==n-1||is_redir(cmd[i+1]))
            {
                fprintf(stderr,"重定向缺少文件名\n");
                return -1;
            }
            i++;
        }
    }
    int j=0;
    for(int i=0;i<n;i++)
    {
        if(!is_redir(cmd[i]))
        {
            cmd[j]=cmd[i];
            j++;
            continue;
        }
        int fd,aim;
        if(strcmp(cmd[i],"<")==0)
        {
            fd=open(cmd[i+1],O_RDONLY);
            aim=0;
        }
        else if()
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