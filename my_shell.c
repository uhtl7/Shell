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
        int flag=0;
        for(int i=0;i<count;i++)
        {
            if(strcmp(args[i],"|")==0)
            {
                pipe_pos=i;
                break;
            }
        }
        char *left_args[100];
        char *right_args[100];
        if(pipe_pos!=-1)
        {
            if(pipe_pos==0 || pipe_pos==count-1)
                {
                    fprintf(stderr,"\"|\"附近有错误\n");
                    continue;
                }
            int l=0;
            int r=0;
            for(int i=0;i<count;i++)
            {
                if(i<pipe_pos)
                {
                    left_args[l++]=args[i];
                }
                if(i>pipe_pos)
                {
                    right_args[r++]=args[i];
                }
            }
            left_args[l]=NULL;
            right_args[r]=NULL;
            int fd[2];
            pipe(fd);
            close(fd[0]);
            close(fd[1]);
            continue; 
        }
        pid_t pid1=fork();
        if(pid1==0)
        {
            execvp(left_args[0],left_args);
            perror("execvp");
            _exit(127);
        }
        else if(pid1>0)
        {
            pid_t pid0=fork();
            if(pid0==0)
            {
                execvp(right_args[0],right_args);
                perror("execvp");
                _exit(127);
            }
            else if(pid0>0)
            {
                waitpid(pid1,NULL,0);
                waitpid(pid0,NULL,0);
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