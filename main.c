/*
 
*/
#include "minishell.h"
 
//2D array to store the external commands, (with rows static, column dynamic)
char *external_commands[155];
char prompt[100] = "minishell$";

int main() 
{
    //to clear the terminal, execute clear
    system("clear");

    
    char input_string[100];
    extract_external_commands(external_commands);
    scan_input(prompt, input_string);
}

//to store the external commands present at .txt file into a 2D array
void extract_external_commands(char **external_commands)
{
    int fd = open("external_commands.txt", O_RDONLY);
    if(fd == -1){
        perror("open");
        // exit(0);
    }

    int row = 0;
    char buffer_ch, temp[20];
    int i = 0;
    while(read(fd, &buffer_ch, 1) == 1){
        if(buffer_ch == '\n'){
            temp[i] = '\0';
            i = 0;
            external_commands[row] = (char *)calloc(strlen(temp) + 1, 1);
            strcpy(external_commands[row], temp);
            // printf("%s\n", external_commands[row]);
            row++;
            strcpy(temp, "");
            continue;
        }
        if(buffer_ch == '\r'){
            continue;
        }
        temp[i] = buffer_ch;
        i++;
    }
    external_commands[row] = NULL;
}