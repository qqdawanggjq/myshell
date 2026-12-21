#include<stdio.h>//fgets,perror,fflush
#include<string.h>//字符串操作
#include<unistd.h>//fork()创建子进程,execvp()执行新程序，替换进程中的旧程序
#include<sys/wait.h>//waitpid()可以指定等待哪一个子进程，wait只能等待任意一个子进程
#include<stdlib.h>//getenv,setenv
#include<fcntl.h>//使用open和文件打开标志
#include<signal.h>//使用信号相关的函数，结构体和常量
#include<errno.h>//使用errno,保存系统调用的错误信息
void my_cd(char * cmd[],int n)//实现cd内置命令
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
        return;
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
int is_redir(char * s)//判断是不是重定向命令
{
    return strcmp(s,"<")==0||strcmp(s,">")==0||strcmp(s,">>")==0;
}
int my_redir(char * cmd[],int n)//实现输入输出的重定向
{
    for(int i=0;i<n;i++)
    {
        if(is_redir(cmd[i]))
        {
            if(i==n-1||is_redir(cmd[i+1]))
            //如果是重定向命令，但下一个还是重定向命令或已经是最后一个
            {
                fprintf(stderr,"重定向缺少文件名\n");
                return -1;
            }
            i++;//跳过文件名
        }
    }
    int j=0;//保存除重定向命令之外的命令
    for(int i=0;i<n;i++)
    {
        if(!is_redir(cmd[i]))
        {
            cmd[j]=cmd[i];
            j++;
            continue;
        }//如果不是重定向命令就保存且跳过
        int fd,aim;
        if(strcmp(cmd[i],"<")==0)
        {
            fd=open(cmd[i+1],O_RDONLY);
            aim=0;
        }
        else if(strcmp(cmd[i],">")==0)
        {
            fd=open(cmd[i+1],O_WRONLY|O_CREAT|O_TRUNC,0666);
            aim=1;//只写，没有就创建，覆盖输出
        }
        else if(strcmp(cmd[i],">>")==0)
        {
            fd=open(cmd[i+1],O_WRONLY|O_CREAT|O_TRUNC,0666);
            aim=1;//只写，没有就创建，追加输出
        }
        if(fd==-1)
        {
            perror(cmd[i+1]);
            return -1;
        }
        if(dup2(fd,aim)==-1)//重新指向输入或输出
        {
            perror("dup2");
            close(fd);
            return -1;
        }
        if(fd!=aim)
        {
            close(fd);//关闭重复的文件描述符
        }
        i++;//跳过文件
    }
    cmd[j]=NULL;
    return 0;
}
void my_sigchld(int sig)
{
    (void)sig;//无需使用信号，防止报错
    int err=errno;//保存原来的错误信号，防止被waitpid修改
    //不阻塞回收所有已经结束的子进程
    while(waitpid(-1,NULL,WNOHANG)>0){}
    errno=err;//改回原来的错误信号
}
// void my_child(int bg,const sigset_t * old)
// {
//     //子进程会继承父进程的对SIGCHLD的屏蔽，但子进程无需屏蔽，在这里恢复
//     if(sigprocmask(SIG_SETMASK,old,NULL)==-1)
//     {
//         perror("sigprocmask");
//         _exit(1);
//     }
//     if(bg)//如果是后台命令，则让进程读端指向/dev/null,这个文件永远为空，
//           //读取时就遇到EOF,后台进程就不会和shell抢夺键盘输入
//     {
//         int fd=open("/dev/null",O_RDONLY);
//         if(fd==-1)
//         {
//             perror("/dev/null");
//             _exit(1);
//         }
//         if(dup2(fd,0)==-1)
//         {
//             perror("dup2");
//             close(fd);
//             _exit(1);
//         }
//         if(fd!=0)
//         {
//             close(fd);
//         }
//     }
// }
void my_child(int bg,int first,pid_t pgid,const sigset_t * old)
{
    //如果是后台命令，就将它放进后台进程组
    //如果pgid等于0,创建进程组，如果不为0,加入进程组
    if(bg&&setpgid(0,pgid)==-1)
    {
        perror("setpgid");
        _exit(1);
    }
    //恢复默认的信号处理方式
    //SIG_DFL : 默认信号处理方式
    //SIGINT : Ctrl+c, SIGQUIT : Ctrl+\

    if(signal(SIGINT,SIG_DFL)==SIG_ERR||signal(SIGQUIT,SIG_DFL)==SIG_ERR)
    {
        perror("signal");
        _exit(1);
    }
    //恢复父进程屏蔽的信号
    if(sigprocmask(SIG_SETMASK,old,NULL)==-1)
    {
        perror("sigprocmask");
        _exit(1);
    }
    //如果是后台命令且是第一个子进程，将标准输入连接/dev/null
    if(bg&&first)
    {
        int fd=open("/dev/null",O_RDONLY);
        if(fd==-1)
        {
            //当打开文件错误的时候，打印的是文件名
            perror("/dev/null");
            _exit(1);
        }
        if(dup2(fd,0)==-1)
        {
            perror("dup2");
            close(fd);
            _exit(1);
        }
        if(fd!=0)
        {
            close(fd);
        }
    }
}
// void my_pipe(char * cmd[],int n,int pos)//实现单管道
// {
//     if(pos==0||pos==n-1)//管道前后必须都有命令
//     {
//         fprintf(stderr,"管道缺少命令\n");
//         return;
//     }
//     cmd[pos]==NULL;//分为管道左右俩个命令
//     char ** right=&cmd[pos+1];//右命令
//     int fd[2];//保存管道的俩个描述符
//     if(pipe(fd)==-1)
//     {
//         perror("pipe");
//         return;
//     }
//     pid_t pid1=fork();//左边的子进程
//     if(pid1==-1)
//     {
//         //失败就关闭管道的读端和写端
//         perror("fork");
//         close(fd[0]);
//         close(fd[1]);
//         return;
//     }
//     if(pid1==0)
//     {
//         //将左进程的写端接入管道写端
//         if(dup2(fd[1],1)==-1)
//         {
//             perror("dup2");
//             _exit(1);
//         }
//         //终端写端已接入管道，子进程的管道端没用了，关闭
//         close(fd[0]);
//         close(fd[1]);
//         execvp(cmd[0],cmd);//执行左命令
//         perror("execvp");
//         _exit(1);
//     }
//     pid_t pid2=fork();//右边的子进程
//     if(pid2==-1)
//     {
//         perror("fork");
//         close(fd[0]);
//         close(fd[1]);
//         //第二个子进程创建失败时还需要等待第一个子进程结束再退出
//         waitpid(pid1,NULL,0);
//         return;
//     }
//     if(pid2==0)
//     {
//         if(dup2(fd[0],0)==-1)
//         {
//             perror("dup2");
//             _exit(1);
//         }
//         close(fd[0]);
//         close(fd[1]);
//         execvp(right[0],right);//执行右命令
//         perror("execvp");
//         _exit(1);
//     }
//     //关闭父进程的管道读端和写端，防止shell卡死
//     close(fd[0]);
//     close(fd[1]);
//     //堵塞等待俩个子进程结束
//     if(waitpid(pid1,NULL,0)==-1)
//     {
//         perror("waitpid");
//     }
//     if(waitpid(pid2,NULL,0)==-1)
//     {
//         perror("waitpid");
//     }
// }
void my_pipe(char * cmd[],int n,int pos,int bg,const sigset_t * old)//实现多管道
{
    char ** command[100];//存放每个管道前后的命令起点
    int num=1;//命令数目，一开始就有一个
    command[0]=cmd;//第一个命令从头开始
    for(int i=pos;i<n;i++)
    {
        if(strcmp(cmd[i],"|")==0)
        {
            if(i==0||i==n-1||cmd[i-1]==NULL)//最后一个指上一个命令也是管道
            {
                fprintf(stderr,"管道缺少命令\n");
                return;
            }
            cmd[i]=NULL;
            command[num]=&cmd[i+1];
            num++;
        }
    }
    int fd[100][2];//保存所有管道描述符
    for(int i=0;i<num-1;i++)//管道数量比命令数量少一
    {
        if(pipe(fd[i])==-1)
        {
            perror("pipe");
            for(int j=0;j<i;j++)//发生错误就关闭之前的所有管道描述符
            {
                close(fd[j][0]);
                close(fd[j][1]);
            }
            return;
        }
    }
    pid_t pid[100];//存放所有子进程pid
    int i=0;//记录成功打开子进程的数目
    for(i=0;i<num;i++)
    {
        pid[i]=fork();
        if(pid[i]==-1)
        {
            perror("fork");
            break;
        }
        if(pid[i]==0)
        {
            //只有第一个子进程且是后台命令才需要接入/dev/null,因为后面的进程读端都是接上一个进程的写端
            //pid[0] : 第一个子进程的pid
            my_child(bg,i==0,pid[0],old);
            //除了第一个子进程外，所有进程的读端连接上一个管道的读端
            if(i>0&&dup2(fd[i-1][0],0)==-1)
            {
                perror("dup2");
                _exit(1);
            }
            //除了最后一个子进程外，所有进程的写端连接这个管道的写端
            if(i<num-1&&dup2(fd[i][1],1)==-1)
            {
                perror("dup2");
                _exit(1);
            }
            //关闭子进程所有管道描述符
            for(int j=0;j<num-1;j++)
            {
                close(fd[j][0]);
                close(fd[j][1]);
            }
            int m=0;//当前命令的字符串个数
            while(command[i][m]!=NULL)
            {
                m++;
            }
            if(my_redir(command[i],m)==-1)//进行重定向并去掉重定向的命令
            {
                _exit(1);
            }
            if(command[i][0]==NULL)//除了重定向外没有其他外部命令
            {
                _exit(0);//正常结束
            }
            //后台命令 -> 将当前子进程放进后台进程组失败 -> 错误不是子进程已执行execvp -> 
            //错误不是子进程不存在 -> 打印错误
            //因为子进程已经切换程序，所以这段代码由父进程执行
            if(bg&&setpgid(pid[i],pid[0])==-1&&errno!=EACCES&&errno!=ESRCH)
            {
                perror("setpgid");
            }
            //执行当前命令
            execvp(command[i][0],command[i]);
            perror(command[i][0]);
            _exit(1);
        }
    }
    //关闭父进程所有管道描述符
    for(int j=0;j<num-1;j++)
    {
        close(fd[j][0]);
        close(fd[j][1]);
    }
    if(bg)
    {
        if(i>0)//如果是后台命令且至少打开了一个子进程
        {
            //打印最后一个成功创建的子进程的pid
            printf("后台 PID: %ld\n",(long)pid[i-1]);
        }
        return;//直接退出，无需后面的阻塞等待
    }
    //等待成功打开的所有子进程
    for(int j=0;j<i;j++)
    {
        if(waitpid(pid[j],NULL,0)==-1)
        {
            perror("waitpid");
        }
    }
}
void my_prompt(void)
{
    const char * user=getenv("USER");//获取USER用户名环境变量
    char host[256]={0};
    char cwd[4096]={0};
    //获取失败或用户名为空
    if(user==NULL||user[0]=='\0')
    {
        user="user";
    }
    if(gethostname(host,sizeof(host))==-1)//获取电脑主机名
    {
        strcpy(host,"host");
    }
    //getcwd保证最后有\0, gethostname不保证最后有\0, 要手动添加
    host[sizeof(host)-1]='\0';
    if(getcwd(cwd,sizeof(cwd))==NULL)//获取绝对路径
    {
        strcpy(cwd,"?");
    }
    if(isatty(STDOUT_FILENO))//判断是否是终端输出
    {
        printf("\033[1;32m%s@%s\033[0m:\033[1;34m%s\033[0m$",user,host,cwd);
    }
    else
    {
        printf("%s@%s:%s$",user,host,cwd);
    }
    fflush(stdout);//立即刷新缓冲区
}
int main()
{
    char str[1024];//存放一整行
    char * cmd[100];//存放命令
    //让shell忽略这俩个信号，只结束子进程，不会结束父进程
    if(signal(SIGINT,SIG_IGN)==SIG_ERR||signal(SIGQUIT,SIG_IGN)==SIG_ERR)
    {
        perror("signal");
        return 1;
    }
    struct sigaction sa={0};//信号处理配置表
    sa.sa_handler=my_sigchld;//收到信号执行哪个函数
    sigemptyset(&sa.sa_mask);//清空信号集合，无需屏蔽任何信号
    //系统调用被信号打断后可以自动继续执行||子进程的暂停和恢复时不产生SIGCHLD通知
    sa.sa_flags=SA_RESETHAND|SA_NOCLDSTOP;
    if(sigaction(SIGCHLD,&sa,NULL)==-1)//正式告诉操作系统如何处理SIGCHLD
    {
        perror("sigaction");
        return 1;
    }
    //mask : 准备屏蔽哪些信号
    //old ：保存之前的屏蔽设置
    sigset_t mask,old;
    sigemptyset(&mask);
    sigaddset(&mask,SIGCHLD);//加入要屏蔽的SIGCHLD,但是还没有正式生效
    while(1)//无限循环，让shell不断接受命令
    {
        //一般缓冲区要满一行或换行符或程序结束才会输出，fflush让立即输出缓冲区内容，且不换行
        my_prompt(); 
        if(fgets(str,sizeof(str),stdin)==NULL)//输入一整行，包括换行符
        {
            break;
        }
        //防止命令过长
        //feof : 判断指定输入流的文件结束标志是否已经设置
        if(strchr(str,'\n')==NULL&&!feof(stdin))//判断命令最后有没有\n,以及是否读到命令结尾
        {
            //再输入一个字符，判断还有没有输入内容
            int c=getchar();
            if(c!='\n'&&c!=EOF)//如果不是\n或EOF,说明命令太长了
            {
                while((c=getchar())!='\n'&&c!=EOF){}//不断读取剩下的字符，直到命令结束，防止下一条命令出错
            }
            fprintf(stderr,"命令过长\n");
            continue;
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
        int bg=0;
        if(strcmp(cmd[n-1],"&")==0)//后台运行的标志，在命令的最后
        {
            bg=1;
            n--;
            cmd[n]=NULL;//去掉后台命令
        }
        if(n==0)
        {
            fprintf(stderr,"后台缺少命令\n");
            continue;
        }
        int pos=-1;//记录管道位置
        for(int i=0;i<n;i++)
        {
            if(strcmp(cmd[i],"|")==0)
            {
                pos=i;
                break;
            }
        }
        if(pos==-1&&!bg)//只有没有管道并且是前台命令的时候，shell自己执行exit和cd
        //不能让后台命令影响父进程
        {
            if(strcmp(cmd[0],"exit")==0)
            {
                break;
            }
            if(strcmp(cmd[0],"cd")==0)
            {
                my_cd(cmd,n);
                continue;
            }
        }
        //正式屏蔽SIGCHLD信号，防止前台waitpid被信号处理函数提前回收
        //SIG_BLOCK ： 在原来的屏蔽集合里添加信号
        if(sigprocmask(SIG_BLOCK,&mask,&old)==-1)
        {
            perror("sigprocmask");
            continue;
        }
        if(pos!=-1)//如果有管道
        {
            my_pipe(cmd,n,pos,bg,&old);
        }
        else//如果没管道
        {
            pid_t pid=fork();
            if(pid==-1)
            {
                perror("fork");
            }
            else if(pid==0)//子进程
            {
                //恢复屏蔽，处理后台默认输入
                //只有这一个子进程，所以它就是第一个，且进程组也就只有它
                my_child(bg,1,0,&old);
                if(my_redir(cmd,n)==-1)//处理重定向
                {
                    _exit(1);
                }
                if(cmd[0]==NULL)
                {
                    _exit(0);
                }
                execvp(cmd[0],cmd);
                perror("execvp");
                _exit(1);
            }
            // else if(bg)//父进程且后台运行
            // {
            //     //打印后台子进程pid,无需等待
            //     printf("后台 PID: %ld\n",(long)pid);
            // }
            else if(bg)//父进程且后台运行
            {
                //上一个是管道后台命令，这个是普通后台命令
                if(setpgid(pid,pid)==-1&&errno!=EACCES&&errno!=ESRCH)
                {
                    perror("setpgid");
                }
                //打印后台进程pid, 无需阻塞等待
                printf("后台 PID: %ld\n",(long)pid);
            }
            else//父进程且前台运行，要等待
            {
                if(waitpid(pid,NULL,0)==-1)
                {
                    perror("waitpid");
                }
            }
        }
        //无论刚才执行的是什么，最后都要恢复信号屏蔽设置，处理SIGCHLD, 回收结束子进程
        if(sigprocmask(SIG_SETMASK,&old,NULL)==-1)
        {
            perror("sigprocmask");
            return 1;
        }
        //管道执行在exit与cd之前，避免将管道中的cd和exit当成父进程中的普通内置命令执行
        // if(pos!=-1)
        // {
        //     my_pipe(cmd,n,pos);
        //     continue;
        // }
        // //先判断n==0,如果cmd[0]=NULL,strcmp("exit",NULL)非法操作
        // if(strcmp("exit",cmd[0])==0)
        // {
        //     break;//退出shell
        // }
        // if(strcmp("cd",cmd[0])==0)//如果是cd,不能在子进程里进行
        // {
        //     my_cd(cmd,n);
        //     continue;//已执行，无需创建子进程
        // }
        // pid_t pid=fork();//创建子进程
        // if(pid==-1)
        // {
        //     perror("fork");
        //     continue;
        // }
        // else if(pid==0)//子进程
        // {
        //     if(my_redir(cmd,n)==-1)
        //     {
        //         _exit(1);
        //     }
        //     if(cmd[0]==NULL)//如果命令只有重定向命令
        //     {
        //         _exit(0);
        //     }            
        //     execvp(cmd[0],cmd);//切换到cmd[0]里的程序，并把所有参数传入
        //     perror("execvp");
        //     _exit(1);//直接结束进程，不会输出缓存区里的输出
        // }
        // else//父进程
        // {
        //     if(waitpid(pid,NULL,0)==-1)//阻塞等待子进程
        //     {
        //         perror("waitpid");
        //     }
        // }
    }
    return 0;
}