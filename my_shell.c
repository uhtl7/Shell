#include<stdio.h>
#include<stdlib.h>//exit()，getenv()
#include<unistd.h>//fork(),getpid(),execvp(),_exit(),getcwd(),chdir(),dup2(),close()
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
        if(strcmp(args[0],"cd")==0)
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
            if(chdir(path)==0)
                strcpy(oldpwd,cwd);
            else
                perror("chdir");
            continue;
        }
        pid_t pid=fork();
        if(pid==0)
        {
          if(strcmp(args[1],">")==0)
          {
            char *filename=args[2];
            args[1]=NULL;
            int fd = open(filename, O_WRONLY | O_CREAT | O_TRUNC, 0644);
            dup2(fd,STDOUT_FILENO);
            close(fd);
          }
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