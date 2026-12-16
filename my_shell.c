#include<stdio.h>
#include<stdlib.h>//exit()，getenv()
#include<unistd.h>//fork(),getpid(),execvp(),_exit(),getcwd(),chdir(),
                //dup2(),close(),pipe()
#include<sys/wait.h>//wait(),waitpid()
#include<string.h>//strtok_r
#include<fcntl.h>//open()
int main()
{
    char *line=NULL;
    size_t cap=0;
    int len=0;
    char oldpwd[4096]="";
    char cwd[4096];
    while((len=getline(&line,&cap,stdin))!=-1)
    {
        if(line[len-1]=='\n')
            line[len-1]='\0'; 
        if(strcmp(line,"q")==0)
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
        int pipe_pos=-1;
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
            for(int i=0;i<pipe_num;i++)
            {
                pipe(fd[i]);
            }
            for(int i=0;i<cmd_num;i++)
            {
                pid_t pid=fork();
                if(pid==0)
                {
                    if(i==0)
                    {
                        dup2(fd[0][1],1);
                    }
                    else if(i<cmd_num-1)
                    {
                        dup2(fd[i-1][0],0);
                        dup2(fd[i][1],1);
                    }
                    else if(i==cmd_num-1)
                    {
                        dup2(fd[pipe_num-1][0],0);
                    }
                    for(int j=0; j<pipe_num; j++)
                    {
                        close(fd[j][0]);
                        close(fd[j][1]);
                    }
                    execvp(cmd[i][0],cmd);
                    perror("execvp");
                    _exit(127);
                }
                else if(pid>0)
                {
                    close(fd[i][0]);
                    close(fd[i][1]);
                    waitpid(pid,NULL,0);
                }
            }
        }
        pid_t pid=fork();
        if(pid==0)
        {
            execvp(args[0],args);
            perror("execvp");
            _exit(127);
        }
        else if(pid>0)
        {
            waitpid(pid,NULL,0);
        }
        else
        {
            perror("fork");
            break;
        }   
    }
    free(line);
    line=NULL;
    return 0;
}
                //int i=0;           // 重定向 //
                //while(args[i]!=NULL)
                //{
                // if(strcmp(args[i],">")==0 || strcmp(args[i],">>")==0 || strcmp(args[i],"<")==0)
                // {
                //     char *filename=args[i+1]; 
                //     if(filename==NULL)
                //     {
                //         fprintf(stderr,"缺少文件名\n");
                //         _exit(2);
                //     }
                //     int fd=0;
                //     if(strcmp(args[i],">")==0)
                //         fd = open(filename, O_WRONLY | O_CREAT | O_TRUNC,0644);
                //     if(strcmp(args[i],">>")==0)
                //         fd = open(filename, O_WRONLY | O_CREAT | O_APPEND,0644);
                //     if(strcmp(args[i],"<")==0)
                //         fd = open(filename,O_RDONLY);
                //     if(fd==-1)
                //     {
                //         perror("open");
                //         _exit(1);
                //     }    
                //     if(strcmp(args[i],"<")==0)
                //         dup2(fd,0);
                //     else
                //         dup2(fd,1);
                //     close(fd);
                //     args[i]=NULL;
                //     int j=i;
                //     while(j+2<=count)
                //     {
                //         args[j]=args[j+2];
                //         j++;
                //     }
                //     count-=2;
                //     args[count]=NULL;
                // }
                // else
                //     i++;
                //}

        // if(strcmp(args[0],"cd")==0)         // cd //
        // {
        //     char *path=args[1];
        //     if(path==NULL)
        //         path=getenv("HOME");
        //     getcwd(cwd,sizeof(cwd));
        //     if(args[1]!=NULL && strcmp(args[1],"-")==0)
        //     {
        //         if(oldpwd[0]=='\0')
        //         {
        //             printf("cd: OLDPWD 未设定\n");
        //             continue;
        //         }
        //         path=oldpwd;
        //     }
        //     if(chdir(path)==0)
        //         strcpy(oldpwd,cwd);
        //     else
        //         perror("chdir");
        //     continue;
        // }                                         