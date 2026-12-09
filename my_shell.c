#include<stdio.h>
#include<stdlib.h>//exit()
#include<unistd.h>//fork(),getpid(),execvp(),_exit()
#include<sys/wait.h>//wait(),waitpid()
#include<string.h>//strtok_r
int main()
{
    printf("please input: \"ls\" or \"pwd\" or \"date\" or \"exit\":\n");
    char *line=NULL;
    size_t cap=0;
    int len=0;
    char*new_line[]={NULL};
    while((len=getline(&line,&cap,stdin))!=-1)
    {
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
        args[count]=NULL;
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