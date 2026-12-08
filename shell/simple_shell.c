#include"shell.h"

#define MAX 1024
#define MAXARGS 50

struct history{
    char* line;
    time_t timeStamp;
    clock_t processor_time;
    pid_t pid;
} ;

struct history history_entry[MAX];
int ind=0;//tracks number of commands


void start_shell(){
    printf("\n\t\t\t********Welcome to simple shell********\n\n");
}

void pipe_exec(char* args[],int n,bool bg,struct history* entry){//n commands, n-1 pipes
    int pipes[2*(n-1)];
    pid_t pid_hist=0;//pid of the last command in the pipeline, recorded by the parent
    

    for(int i=0; i<n-1; i++){
        if(pipe(pipes+2*i)==-1) {//passes address of next pair of fds, since pipe can take only 2 elements
            perror("pipe failed");
            return;
        }
    }
    for(int i=0; i<n; i++){

        char* command_list[MAXARGS];
        char* command=args[i];
        char* token;
        
        token = strtok(command," ");
        int k=0;
        while(token!=NULL){
            command_list[k++] = token;
            token = strtok(NULL," ");
        }
        command_list[k]=NULL;
        
        pid_t pid = fork();
        if(pid<0){
            perror("fork failed");
            return;
        }
        if(pid>0){
            pid_hist=pid;
        }
        else if(pid==0){
            pid_hist=getpid();
            if(i>0){
             if(dup2(pipes[2*(i -1)], STDIN_FILENO)==-1){//connects input of current command to redd end of previous pipe
                    
                    perror("dup2 stdin failed");
                    exit(1);
                }
            }
            if(i<n-1){
                if(dup2(pipes[2*i+1], STDOUT_FILENO)==-1){//writes anything in stdout to write end of next pipe
                    perror("dup2 stdout failed");
                    exit(1);
                }

            }

            for(int j=0; j<2*(n-1); j++){
                close(pipes[j]);
            }
           
            //will return pid of last command
            if(execvp(command_list[0], command_list)==-1){
                perror("exec failed");
                exit(1);
            }
            exit(0);
        } 
    }

    for(int k=0; k<2*(n-1); k++){
        close(pipes[k]);
    }

    if(!bg){//doesn't wait for children if ampersand is there
        for(int j=0; j<n; j++){
           wait(NULL);
        }
    }
    entry->pid=pid_hist;
    if(bg){
        printf("[1] %d\n",pid_hist);    
    }
    
}
void execute_command(char* args[], bool bg,struct history* entry){
    pid_t pid1 =fork();
    if(pid1<0){
        perror("fork failed");
        return;
    }
    else if(pid1==0){
        if(execvp(args[0], args)==-1){
            perror("exec failed");
            exit(1);
        }
        exit(0);
    }

    if(!bg){
        waitpid(pid1, NULL, 0);
    }
    entry->pid=pid1;//the child's pid, known only in the parent
    if(bg){
        printf("[1] %d\n",pid1);
    }
}
char* get_time(time_t time){//converts time to a readable format
    struct tm *time_read;
    char* time_str= (char*)malloc(100 * sizeof(char));
    if(time_str==NULL){
        perror("malloc failed");
        exit(1);    
    }

    time_read=localtime(&time);
    strftime(time_str,100,"%Y-%m-%d %H:%M:%S",time_read);

    return time_str;
}
void print_history(){
    printf("\n\t\t\tShell History\n\n");
 
    for(int i=0; i<MAX; i++){
        if(history_entry[i].line!=NULL){
            char* curr_time = get_time(history_entry[i].timeStamp);
            printf("[%d] %-25s %-6d %-6ld %-19s\n",i+1,history_entry[i].line,history_entry[i].pid,history_entry[i].processor_time, get_time(history_entry[i].timeStamp));
            free(curr_time);
        }
        else{
            break;
        }
    }
}
bool ampersand_check(char *command) {
    
    int len = strlen(command);
    while (len>0 && isspace((unsigned char)command[len - 1])) {
        command[len-1] ='\0'; 
        len--;
    }

    if (len>0 && command[len-1]=='&') {
        command[len-1]='\0'; 
        return true;
    }
    return false;
}
void parse_input(struct history *entry){
    int arg_len;

      time_t t=time(NULL);
        clock_t t1=clock();
    
    size_t n =0;
    char* command = NULL;


    
    int inp = getline(&command, &n, stdin);//getline dynamically allocates memory to command and changes n accordingly

    if(inp==-1){
        if(feof(stdin)){//end of input (Ctrl+D or end of a piped script): leave like `exit`
            printf("\n");
            print_history();
            exit(0);
        }
        else{
            perror("input parsing failed");
            return;
        }
    }
    
    bool bg = ampersand_check(command);

    if(command[inp - 1]=='\n'){//convert to null terminated string 
        command[inp - 1]='\0';
    }

    entry->line=strdup(command);
   
    
    char* args[MAXARGS];
    char* token;

    char* delim1=" ";
    char* delim2="|";


    if(strchr(command,'|')!=NULL){//if pipe is present
    
        token = strtok(command, delim2);
        int i=0;
        while(token!=NULL){
            args[i++] = token;
            token = strtok(NULL, delim2);
        }
        args[i]=NULL;
        
        pipe_exec(args,i,bg,entry);
        return;

    }
    else{
        token = strtok(command, delim1);
        int i=0;
        while(token!=NULL){
            args[i++] = token;
            token = strtok(NULL, delim1);
        }
        args[i]=NULL;
        arg_len=i;
    }

    if(args[0]==NULL){
        return;
    }
    else if(strcmp(args[0], "exit")==0){
        printf("\n");

        clock_t t2=clock();
        entry->processor_time = (t2-t1);
        entry->timeStamp=t;
        entry->pid=getpid();
        history_entry[ind++]=*entry;

        print_history();

        printf("\n");
        exit(0);
    }
    else if(strcmp(args[0], "cd")==0){
        entry->pid=getpid();
        if(chdir(args[1])!=0){
            perror("cd failed");
            return;
        }
        return;
    }
    else if(strcmp(args[0], "echo")==0){
        int i=1;
        while((i<arg_len) && strcmp(args[i],"$$")!=0){
            printf("%s ",args[i]) ;
            i++;
        } 
        if(args[1]!=NULL && strcmp(args[1],"$$")==0){
            printf("%d", getpid());
        }
        printf("\n");
        entry->pid=getpid();
        free(command);
        return;//builtin: don't also run /bin/echo
    }
    execute_command(args,bg,entry);
    free(command);
}




void simple_shell(){
    start_shell();
    while(true){
        struct history *entry;
        entry = (struct history*)malloc(sizeof(struct history));
        if(entry==NULL){
            perror("malloc failed");
            break;        
        }

        char*cwd;
        cwd = getcwd(NULL, 0);
        printf("user@simpleShell:~%s$ ",cwd);
        fflush(stdout);//flush before any fork, or children re-print buffered output
        free(cwd);

        time_t t=time(NULL);
        clock_t t1=clock();

        parse_input(entry);

        clock_t t2=clock();

        entry->processor_time = (t2-t1);
        entry->timeStamp=t;
        history_entry[ind++]=*entry;
    }
    print_history();
}
void handle_sigint(int sig){//prints history on Ctrl+C  //auto cleanup
    printf("\n");
    print_history();
    printf("\n");
    exit(0);
}


int main(){
    signal(SIGINT, handle_sigint);
    simple_shell();

    return 0;
}
