#include "minishell.h"

//to store extracted command from input_string
char *cmd_buff;
//2D array of builtin commands
extern char *builtins[];
//2D array of external commands
extern char *external_commands[];
//to store the status of process
int status;
//to store the pid returned by fork
int pid;
//character array storing prompt string
extern char prompt[100];

//head of single linked list for the stopped processes
sll_job *head = NULL;

//backup for input string
char backup[100];


void scan_input(char *prompt, char *input_string)
{
    cmd_buff = (char *)malloc(1);
    signal(SIGINT, signal_handler);
    signal(SIGTSTP, signal_handler);

    while(1)
    {
        // signal(SIGINT, signal_handler);
        // signal(SIGTSTP, signal_handler);

        //print the prompt
        printf(ANSI_COLOR_BLUE"%s"ANSI_COLOR_RESET, prompt);

        memset(input_string, 0, sizeof(input_string));
        __fpurge(stdin);
        scanf("%[^\n]", input_string);
        strcpy(backup, input_string);
        //checking for prompt string change
        if(copy_change(prompt, input_string) == 1){
            continue;
        }   

        //separating the command from the input string
        char *cmd = get_command(input_string);
        // printf("command - %s\n", cmd);

        int cmd_type = check_command_type(cmd);
        // printf("command type : %d\n", cmd_type);

        if(cmd_type == BUILTIN){
            execute_internal_commands(input_string);
            continue;
        }
        else if(cmd_type == EXTERNAL){
            execute_external_commands(input_string);
            continue;
        }
        else if(cmd_type == NO_COMMAND){
            if(strcmp(cmd, ""))
                printf("%s: command not found\n", input_string);
        }
    }
}

//to change the prompting using PS1
int copy_change(char *prompt, char *input_string)
{
    if(strstr(input_string, "PS1")){
        if(strncmp(input_string, "PS1=", 4) == 0){
            if(!(input_string[4] == ' ' || input_string[4] == '\0')){
                strcpy(prompt, input_string + 4);
                return 1;   
            }
            else{
                printf("%s: command not found\n", input_string + 4);
                return 1;
            }
        }
        else{
            printf("PS1: command not found\n");
            return 1;
        }
    }
    return 0;
}

//extract the command from the prompt
char *get_command(char *input_string)
{
    int size = 0, i;
    for(i = 0; input_string[i]; i++){
        if(input_string[i] == ' '){
            size = i;
            break;
        }
    }
    // static char cmd[size + 1];
    if(size == 0){
        size = i;
    }
    cmd_buff = realloc(cmd_buff, size + 1);
    memset(cmd_buff, 0, size + 1);
    strncpy(cmd_buff, input_string, size);
    return cmd_buff;
}

//check whether internal, external or no_command
int check_command_type(char *command)
{
    //check internal command or not
    for(int i = 0; builtins[i]; i++){
        if(strcmp(command, builtins[i]) == 0){
            return BUILTIN;
        }
    }

    //check external command or not
    for(int i = 0; external_commands[i]; i++){
        if(strcmp(command, external_commands[i]) == 0){
            return EXTERNAL;
        }
    }
    return NO_COMMAND;
}

//to execute internal commands
void execute_internal_commands(char *input_string)
{
    char command[10] = {0}, argument[20] = {0};
    sscanf(input_string, "%s %[^\n]", command, argument);
    // printf("command : %s, arg : %s\n", command, argument);
    if(strcmp(command, "exit") == 0){
        exit(0);
    }
    else if(strcmp(command, "pwd") == 0){
        char path[100] = {0};
        if(getcwd(path, sizeof(path)) != NULL){
            printf("%s\n", path);
        }
        return;
    }
    else if(strcmp(command, "cd") == 0){
        chdir(argument);
        return;
    }
    else if(strcmp(command, "echo") == 0){
        echo(input_string, status);
        return;
    }
    else if(strcmp(command, "jobs") == 0){
        print_list(head);
        return;
    }
    else if(strcmp(command, "fg") == 0){
        if(head == NULL){
            printf("fg: current: no such job\n");
            return;
        }

        int fg_pid = head -> pid;
        char cmd[30] = {0};
        strcpy(cmd, head -> cmd);
        printf("%s\n", cmd);
        //to continue last stopped process
        kill(fg_pid, SIGCONT);
        delete_at_first(&head);

        waitpid(fg_pid, &status, WUNTRACED);
        if(WIFSTOPPED(status)){
            insert_at_first(&head, fg_pid, cmd);
        }
        return;
    }
    else if(strcmp(command, "bg") == 0){
        if(head == NULL){
            printf("bg: current: no such job\n");
            return;
        }
        
        printf("[%d] %s &\n", head -> pid, head -> cmd);
        kill(head -> pid, SIGCONT);
        delete_at_first(&head);
        return;
    }
}

//to execute special variables
void echo(char *input_string, int status)
{
    if(strcmp(input_string, "echo $$") == 0){
        printf("%d\n", getpid());
        return;
    }
    else if(strcmp(input_string, "echo $?") == 0){
        //exit status of previous process
        printf("%d\n", WIFEXITED(status));
        return;
    }
    else if(strcmp(input_string, "echo SHELL") == 0){
        printf("%s\n", getenv("SHELL"));
        return;
    }
    else{
        printf("\n");
    }
}

//to execute external commands
void execute_external_commands(char *input_string)
{
    // printf("inside execute_external_commands()\n");
    
    //converting the input string to argument vector array.
    char *argv[10];
    argv[0] = strtok(input_string, " ");
    if(argv[0] != NULL){
        for(int i = 1; ; i++){
            argv[i] = strtok(NULL, " ");
            if(argv[i] == NULL){
                break;
            }
        }
    }

    int index[10] = {-1};//to store the index of pipe
    int pipe_count = 0;
    for(int i = 0; argv[i]; i++){
        if(strcmp(argv[i], "|") == 0){
            index[++pipe_count] = i;
            argv[i] = NULL;
        }
    }

    if(pipe_count > 0){
        n_pipe(argv, pipe_count, index);
        return;
    }
    
    //if there is no pipe :
    pid = fork();
    if(pid == 0){
        // printf("inside child()\n");
        signal(SIGINT, SIG_DFL);
        signal(SIGTSTP, SIG_DFL);
        execvp(argv[0], argv);
        exit(0);
    }
    else if(pid > 0){
        //to ignore SIGINT and SIGTSTP
        signal(SIGINT, SIG_IGN);
        signal(SIGTSTP, SIG_IGN);
        waitpid(pid, &status, WUNTRACED);
        if(WIFSTOPPED(status)){
            // printf("process stopped\n");
            insert_at_first(&head, pid, backup);
        }
        signal(SIGINT, signal_handler);
        signal(SIGTSTP, signal_handler);
    }
}

//to execute commands containing one or more pipes
void n_pipe(char **argv, int pipe_count, int *index)
{
    // printf("inside n_pipe()\n");
    int stdin_duplicate = dup(0);
    int stdout_duplicate = dup(1);
    for(int i = 0; i <= pipe_count; i++)
    {
        int pip[2];
        if(i < pipe_count){
            pipe(pip);
        }
        pid = fork();
        if(pid == 0){
            signal(SIGINT, SIG_DFL);
            signal(SIGTSTP, SIG_DFL);
            if(i < pipe_count){
                close(pip[0]);
                dup2(pip[1], 1);
            }
            execvp(argv[index[i] + 1], argv + index[i] + 1);
        }
        if(pid > 0){
            signal(SIGINT, SIG_IGN);
            signal(SIGTSTP, SIG_IGN);
            if(i < pipe_count){
                close(pip[1]);
                dup2(pip[0], 0);
                close(pip[0]);
            }
        }
    }
    for(int i = 0; i < pipe_count; i++){
        wait(&status);
        wait(&status);
        wait(&status);
    }
    dup2(stdin_duplicate, 0);
    dup2(stdout_duplicate, 1);
    signal(SIGINT, signal_handler);
    signal(SIGTSTP, signal_handler);
}

//to handle the sihnals in the minishell
void signal_handler(int sig_num)
{
    if(sig_num == SIGINT)
    {
        printf(ANSI_COLOR_BLUE"\n%s"ANSI_COLOR_RESET, prompt);
        fflush(stdout);
    }
    else if(sig_num == SIGTSTP){
        waitpid(-1, &status, WNOHANG);
    }
}

//to insert the newly stopped process to the jobs list
void insert_at_first(sll_job **head, int pid, char *cmd)
{
    sll_job *new = calloc(sizeof(sll_job), 1);
    if(new == NULL){
        return;
    }
    new -> cmd = calloc(strlen(cmd) + 1, 1);
    strcpy(new -> cmd, cmd);
    new -> pid = pid;
    new -> link = NULL;

    new -> link = *head;
    *head = new;
}

//to print the jobs list
void print_list(sll_job *head)
{
    if(head == NULL){
        return;
    }

    sll_job *temp = head;
    while(temp){
        printf("[%d] Stopped %s\n", temp -> pid, temp -> cmd);
        temp = temp -> link;
    }
}

//to delete a node from the jobs list
void delete_at_first(sll_job **head)
{
    if(*head == NULL){
        return;
    }

    sll_job *temp = *head;
    *head = temp -> link;
    free(temp);
}