#include<stdio.h>
#include<string.h>//字符串操作
#include<unistd.h>//fork(),execvp()
#include<sys/wait.h>//
int main()
{
    char str[1024];//存放一整行
    char * cmd[100];//存放命令
    while(1)
    {
        printf("myshell$");
        fflush(stdout);
        if(fgets(str,sizeof(str),stdin)==NULL)
        {
            break;
        }
        char * p=strtok(str," \t\n");
        int n=0;
        while(p!=NULL&&n<99)
        {
            cmd[n]=p;
            n++;
            p=strtok(NULL," \t\n");
        }
        if(p!=NULL)
        {
            printf("参数过多\n");
            continue;
        }
        cmd[n]=NULL;
        if(n==0)
        {
            continue;
        }
        //先判断n==0,如果cmd[0]=NULL,strcmp("exit",NULL)非法操作
        if(strcmp("exit",cmd[0])==0)
        {
            break;
        }
        pid_t pid=fork();
        if(pid==-1)
        {
            perror("fork");
            continue;
        }
        else if(pid==0)
        {
            execvp(cmd[0],cmd);
            perror("execvp");
            _exit(1);
        }
        else
        {
            if(waitpid(pid,NULL,0)==-1)
            {
                perror("waitpid");
            }
        }
    }
    return 0;
}