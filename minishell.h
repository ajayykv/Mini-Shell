#ifndef MAIN_H
#define MAIN_H

#include <stdio.h>
#include <stdio_ext.h>
#include <string.h>
#include <stdlib.h>
#include <stdio_ext.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#include <signal.h>
#include <sys/wait.h>
 

#define BUILTIN		1
#define EXTERNAL	2
#define NO_COMMAND  3

#define ANSI_COLOR_RED     "\x1b[31m"
#define ANSI_COLOR_GREEN   "\x1b[32m"
#define ANSI_COLOR_YELLOW  "\x1b[33m"
#define ANSI_COLOR_BLUE    "\x1b[34m"
#define ANSI_COLOR_MAGENTA "\x1b[35m"
#define ANSI_COLOR_CYAN    "\x1b[36m"
#define ANSI_COLOR_RESET   "\x1b[0m"

typedef struct Job
{
    char *cmd;
    unsigned int pid;
    struct Job *link;
}sll_job;

//to receive the prompt string and process it
void scan_input(char *prompt, char *input_string);

//extract the command from the prompt
char *get_command(char *input_string);

//to change the prompting using PS1
int copy_change(char *prompt, char *input_string);

//check whether internal, external or no_command
int check_command_type(char *command);

//to execute special variables
void echo(char *input_string, int status);

//to execute internal commands
void execute_internal_commands(char *input_string);

//to execute external commands
void execute_external_commands(char *input_string);

//to handle the sihnals in the minishell
void signal_handler(int sig_num);

//to store the external commands present at .txt file into a 2D array
void extract_external_commands(char **external_commands);

//to execute commands containing one or more pipes
void n_pipe(char **argv, int pipe_count, int *index);

//to insert the newly stopped process to the jobs list
void insert_at_first(sll_job **head, int pid, char *cmd);

//to print the jobs list
void print_list(sll_job *head);

//to delete a node from the jobs list
void delete_at_first(sll_job **head);

#endif