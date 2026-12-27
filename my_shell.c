#include<stdio.h>
#include<stdlib.h>//exit()，getenv()
#include<unistd.h>//fork(),getpid(),execvp(),_exit(),getcwd(),chdir(),
                //dup2(),close(),pipe(),gethostname()
#include<sys/wait.h>//wait(),waitpid(),WNOHANG
#include<string.h>//strtok_r
#include<fcntl.h>//open()
#include<signal.h>//sigaction(),sigprocmask(),sigemptyset()
            //struct sigaction,signal()
void print()
{
    char user_name[256];
    char host_name[256];
    char cwd[4096];
    char *home=getenv("HOME");
    char *user=getenv("USER");
    strcpy(user_name,user);
    gethostname(host_name,sizeof(host_name));
    getcwd(cwd,sizeof(cwd));
    if(strcmp(cwd,home)==0)
    {
        strcpy(cwd,"~");
    }
    else if(strncmp(cwd,home,strlen(home))==0 && cwd[strlen(home)]=='/')
    {
        memmove(cwd+1,cwd+strlen(home),strlen(cwd+strlen(home))+1);
        cwd[0]='~';
    }
    printf("\033[32m%s@%s\033[0m:\033[34m%s\033[0m$",user_name,host_name,cwd);
    fflush(stdout);
}            
void sigchld_handler(int signum)
{
    while(waitpid(-1,NULL,WNOHANG)>0);
}
int main(int argc,char*argv[])
{
    FILE*input=stdin;
    if(argc>2)
    {
        fprintf(stderr,"参数过多\n");
        return 1;
    }
    if(argc==2)
    {
        input=fopen(argv[1],"r");
        if(input==NULL)
        {
            perror("fopen");
            return 1;
        }
    }
    struct sigaction sa;
    sa.sa_handler=sigchld_handler;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags=SA_RESTART;
    signal(SIGINT,SIG_IGN);
    signal(SIGQUIT,SIG_IGN);
    if(sigaction(SIGCHLD,&sa,NULL)==-1)
    {
        perror("sigaction");
        return 1;
    }
    char *line=NULL;
    size_t cap=0;
    int len=0;
    char oldpwd[4096]="";
    char cwd[4096];
    while(1)
    {
        if(input==stdin)
            print();
        if((len=getline(&line,&cap,input))==-1)
            break;
        if(line[len-1]=='\n')
            line[len-1]='\0'; 
        if(strcmp(line,"exit")==0)
            break;
        char *args[100];
        int count=0;
        char *saveptr=NULL;
        char*pd=strtok_r(line," ",&saveptr);
        while(pd)
        {
            args[count++]=pd;
            pd=strtok_r(NULL," ",&saveptr);
        }
        if(count==0)
            continue;
        args[count]=NULL;
        int background=0;
        if(strcmp(args[count-1],"&")==0)
        {
            background=1;
            args[count-1]=NULL;
            count--;
        }
        if(count==0)
            continue;
        if(strcmp(args[0],"cd")==0)         // cd //
        {
            char *path=args[1];
            if(path==NULL)
                path=getenv("HOME");
            getcwd(cwd,sizeof(cwd));
            if(args[1]!=NULL && strcmp(args[1],"-")==0)
            {
                if(oldpwd[0]=='\0')
                {
                    printf("cd: OLDPWD 未设定\n");
                    continue;
                }
                path=oldpwd;
            }
            char newpath[4096];
            if(path[0]=='~')
            {
                if(path[1]=='\0')
                    path=getenv("HOME");
                else if(path[1]=='/')
                {
                    snprintf(newpath,sizeof(newpath),"%s%s",getenv("HOME"),path+1);
                    path=newpath;
                }    
            }
            if(chdir(path)==0)
                strcpy(oldpwd,cwd);
            else
                perror("chdir");
            continue;
        }      
        int pipe_pos=-1;      //管道
        int pipe_num=0;
        int pipe_err=0;
        for(int i=0;i<count;i++)
        {
            if(strcmp(args[i],"|")==0)
            {
                if(i==0 || i==count-1)
                {
                    fprintf(stderr,"\"|\"附近有错误\n");
                    pipe_err=1;
                    break;
                }
                if(strcmp(args[i+1],"|")==0)
                {
                    fprintf(stderr,"\"|\"附近有错误\n");
                    pipe_err=1;
                    break;
                }
                pipe_pos=i;
                pipe_num++;
            }
        }
        if(pipe_err)
        {
            continue;
        }
        sigset_t set,oldset;
        sigemptyset(&set);
        sigaddset(&set,SIGCHLD);
        sigprocmask(SIG_BLOCK,&set,&oldset); 
        if(pipe_pos!=-1)
        {
            char *cmd[100][100];
            int cmd_row=0;
            int cmd_col=0;
            for(int i=0;i<count;i++)
            {
                if(strcmp(args[i],"|")==0)
                {
                    cmd[cmd_row][cmd_col]=NULL;
                    cmd_row++;
                    cmd_col=0;
                    continue;   
                }
                cmd[cmd_row][cmd_col]=args[i];
                cmd_col++;
            }
            cmd[cmd_row][cmd_col]=NULL;
            int fd[100][2];
            int cmd_num=pipe_num+1;
            int pids[100];
            for(int i=0;i<pipe_num;i++)
            {
                pipe(fd[i]);
            }
            for(int i=0;i<cmd_num;i++)
            {
                pid_t pid=fork();
                if(pid==0)
                {
                    signal(SIGINT,SIG_DFL);
                    signal(SIGQUIT,SIG_DFL);
                    if(i==0)
                    {
                        dup2(fd[0][1],1);
                        int j=0;
                        while(cmd[0][j]!=NULL)
                        {
                            int is_input=strcmp(cmd[0][j],"<")==0;
                            int is_file=strcmp(cmd[0][j],">")==0;
                            int is_append=strcmp(cmd[0][j],">>")==0;
                            if(!is_append && !is_input && !is_file)
                            {
                                j++;
                                continue;
                            }
                            char *filename=cmd[0][j+1]; 
                            if(filename==NULL)
                            {
                                fprintf(stderr,"缺少文件名\n");
                                _exit(2);
                            }
                            int file_fd;
                            if(is_input)
                            {
                                file_fd=open(filename,O_RDONLY);
                            }
                            else if(is_file)
                            {
                                file_fd=open(filename,O_WRONLY | O_CREAT | O_TRUNC,0644);
                            }
                            else
                            {
                                file_fd=open(filename,O_WRONLY | O_CREAT | O_APPEND,0644);
                            }
                            if(file_fd==-1)
                            {
                                perror("open");
                                _exit(1);
                            }    
                            if(is_input)
                                dup2(file_fd,0);
                            else
                                dup2(file_fd,1);
                            close(file_fd);    
                            int k=j;
                            while(cmd[0][k+2]!=NULL)
                            {
                                cmd[0][k]=cmd[0][k+2];
                                k++;
                            }
                            cmd[0][k]=NULL; 
                        }
                    }
                    else if(i<cmd_num-1)
                    {
                        dup2(fd[i-1][0],0);
                        dup2(fd[i][1],1);
                    }
                    else if(i==cmd_num-1)
                    {
                        dup2(fd[i-1][0],0);
                        int j=0;
                        while(cmd[i][j]!=NULL)
                        {
                            if(strcmp(cmd[i][j],"<")!=0 && strcmp(cmd[i][j],">")!=0 && strcmp(cmd[i][j],">>")!=0)
                            {
                                j++;
                                continue;
                            }
                            char *filename=cmd[i][j+1];
                            if(filename==NULL)
                            {
                                fprintf(stderr,"缺少文件名\n");
                                _exit(2);
                            }
                            int file_fd;
                            int flag=0;
                            if(strcmp(cmd[i][j],"<")==0)
                            {
                                file_fd=open(filename,O_RDONLY);
                                flag=0;
                            }
                            else if(strcmp(cmd[i][j],">")==0)
                            {
                                file_fd=open(filename,O_WRONLY | O_CREAT | O_TRUNC,0644);
                                flag=1;
                            }
                            else
                            {
                                file_fd=open(filename,O_WRONLY | O_CREAT | O_APPEND,0644);
                                flag=1;
                            }
                            if(file_fd==-1)
                            {
                                perror("open");
                                _exit(1);
                            }
                            dup2(file_fd,flag);
                            close(file_fd);
                            int k=j;
                            while(cmd[i][k+2]!=NULL)
                            {
                                cmd[i][k]=cmd[i][k+2];
                                k++;
                            }
                            cmd[i][k]=NULL;
                        }
                    }
                    for(int j=0; j<pipe_num; j++)
                    {
                        close(fd[j][0]);
                        close(fd[j][1]);
                    }
                    sigprocmask(SIG_SETMASK,&oldset,NULL);
                    execvp(cmd[i][0],cmd[i]);
                    perror("execvp");
                    _exit(127);
                }
                else if(pid>0)
                {
                    pids[i]=pid;
                }
                else
                {
                    perror("fork");
                    break;
                }
            }
            for(int j=0;j<pipe_num;j++)
            {
                close(fd[j][1]);
                close(fd[j][0]);
            }
            for(int i=0;i<cmd_num;i++)
            {
                if(background==0)
                    waitpid(pids[i],NULL,0);
            }
            sigprocmask(SIG_SETMASK,&oldset,NULL);
            continue;
        }
        pid_t pid=fork();
        if(pid==0)
        {
            signal(SIGINT, SIG_DFL);
            signal(SIGQUIT,SIG_DFL);
            sigprocmask(SIG_SETMASK,&oldset,NULL);
            int i=0;           // 重定向 //
            while(args[i]!=NULL)
            {
                if(strcmp(args[i],">")==0 || strcmp(args[i],">>")==0 || strcmp(args[i],"<")==0)
                {
                    char *filename=args[i+1]; 
                    if(filename==NULL)
                    {
                        fprintf(stderr,"缺少文件名\n");
                        _exit(2);
                    }
                    int fd=0;
                    if(strcmp(args[i],">")==0)
                        fd = open(filename, O_WRONLY | O_CREAT | O_TRUNC,0644);
                    if(strcmp(args[i],">>")==0)
                        fd = open(filename, O_WRONLY | O_CREAT | O_APPEND,0644);
                    if(strcmp(args[i],"<")==0)
                        fd = open(filename,O_RDONLY);
                    if(fd==-1)
                    {
                        perror("open");
                        _exit(1);
                    }    
                    if(strcmp(args[i],"<")==0)
                        dup2(fd,0);
                    else
                        dup2(fd,1);
                    close(fd);
                    args[i]=NULL;
                    int j=i;
                    while(j+2<=count)
                    {
                        args[j]=args[j+2];
                        j++;
                    }
                    count-=2;
                    args[count]=NULL;
                }
                else
                    i++;
            }
            execvp(args[0],args);
            perror("execvp");
            _exit(127);
        }
        else if(pid>0)
        {
            if(background==0)
                waitpid(pid,NULL,0);     
            sigprocmask(SIG_SETMASK,&oldset,NULL);               
        }
        else
        {
            perror("fork");
            sigprocmask(SIG_SETMASK,&oldset,NULL);
            break;
        }   
    }
    if(input!=stdin)
        fclose(input);
    free(line);
    line=NULL;
    return 0;  
}