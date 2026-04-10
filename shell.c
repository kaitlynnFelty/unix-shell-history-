#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <signal.h>
#include <string.h>
#include <errno.h>
#include <fcntl.h>
#include <sys/stat.h>

#define MAX_LINE 80 /* 80 chars per line, per command, should be enough. */
#define HISTORY_COUNT 10 /* store last 10 commands */
/*Name history file as <your-cse-userid>.history */
#define HISTORY_FILE "felty.21.history"

/*Global Variables */
/*any data that it must access in your program must be declared globally */
char history[HISTORY_COUNT][MAX_LINE]; /*stores last 10 commands*/
int history_index = 0; /*total number of commands entered */
char originalInput[MAX_LINE]; /*holds original command input*/

/*prototypes to load and save*/
void load_history_from_file(void);
void save_history_to_file(void);

/*load history from HISTORY_FILE into circular history buffer*/
void load_history_from_file(void) {
   /*open history file for reading using unbuffered system call open()*/
   int fd = open(HISTORY_FILE, O_RDONLY);
   if (fd < 0) {
        /*file does not exist yet during first run so leave history empty */
        return;
    }

    char line[MAX_LINE];
    int len = 0;
    char ch;
    ssize_t n;

    history_index = 0;  /* reconstruct history_index from file */
    /*read file one character at a time using read()*/
    while ((n = read(fd, &ch, 1)) > 0) {
        if (ch == '\n') {
            if (len > 0) {
                line[len] = '\0';
                strncpy(history[history_index % HISTORY_COUNT], line, MAX_LINE);
                history[history_index % HISTORY_COUNT][MAX_LINE - 1] = '\0';
                history_index++;
                len = 0;
            }
        } else {
            if (len < MAX_LINE - 1) {
                line[len++] = ch;
            }
           
        }
    }

    /*handle case where file doesn't end with newline */
    if (len > 0) {
        line[len] = '\0';
        strncpy(history[history_index % HISTORY_COUNT], line, MAX_LINE);
        history[history_index % HISTORY_COUNT][MAX_LINE - 1] = '\0';
        history_index++;
    }
    /*close history file*/
    close(fd);
}

/*save contents of history buffer into file before it exits. write current contents of history buffer to HISTORY_FILE using open() and write()*/
void save_history_to_file(void) {
    /*open history file for writing*/
    int fd = open(HISTORY_FILE,
                  O_WRONLY | O_CREAT | O_TRUNC,
                  S_IRUSR | S_IWUSR | S_IRGRP | S_IROTH);

    if (fd < 0) {
        perror("open history file");
        return;
    }
    /*only sttore up to last HISTORY_COUNT commands in buffer*/
    int start = 0;
    if (history_index > HISTORY_COUNT) {
        start = history_index - HISTORY_COUNT;
    }
    /*write each command as a separate line using write*/
    for (int i = start; i < history_index; i++) {
        char line[MAX_LINE + 2];
        int len = snprintf(line, sizeof(line), "%s\n",
                           history[i % HISTORY_COUNT]);
        if (len > 0) {
            /* unbuffered write to history file */
            ssize_t written = write(fd, line, len);
            (void)written; /* ignore errors for now */
        }
    }

    close(fd);
}
/*Signal handler function*/
/*Called when user enters <Ctrl>-C*/
/*Prints last 10 commands and re-prompts user*/
void handle_SIGINT(int sig) {
    int i;
    write(STDOUT_FILENO, "\nCommand History:\n", 18);
    /*figure out where to start printing (last 10 commands) */
    int start;
    if (history_index > HISTORY_COUNT) {
        start = history_index - HISTORY_COUNT;
    } else {
        start = 0;
    }
    /*print each command with its number */
    for (i = start; i < history_index; i++) {
         char buffer[120];
	 /*create simple numbered line lik "1: ls \n" */
	 sprintf(buffer, "%d: %s\n", i + 1, history[i % HISTORY_COUNT]);
	 write(STDOUT_FILENO, buffer, strlen(buffer));
    }
    /* print prompt again after showing hisotry */
    write(STDOUT_FILENO, "COMMAND->", 9);
    fflush(stdout);
}

/*
 * setup() reads in the next command line, separating it into distinct tokens
 * using whitespace as delimiters. setup() sets the args parameter as a
 * null-terminated string.
 */

void setup(char inputBuffer[], char *args[],int *background)
{
    int length, /* # of characters in the command line */
        i,      /* loop index for accessing inputBuffer array */
        start,  /* index where beginning of next command parameter is */
        ct;     /* index of where to place the next parameter into args[] */

    ct = 0;
    
    /* read what the user enters on the command line */
    length = read(STDIN_FILENO, inputBuffer, MAX_LINE);
    strncpy(originalInput, inputBuffer, MAX_LINE);
    originalInput[MAX_LINE - 1] = '\0';
    /*Added loop since was getting error reading command at end of program*/
    /* if read() was interrupted by Ctrl C (EINTR), just return gracefully */
    /*loop prevents interrupted system call error and re-prompts user*/
    if (length < 0 && errno == EINTR) {
        inputBuffer[0] = '\0';
	args[0] = NULL;
	return;
    }
    

    start = -1;
    /*end of file Ctrl D terminates the shell */
    if (length == 0) {
        save_history_to_file(); /*save history before exiting*/
        exit(0);            /* ^d was entered, end of user command stream */
    }
    if (length < 0 && errno == EINTR) {
        inputBuffer[0] = '\0';
        args[0] = NULL;
        return;
    }

    if (length < 0){
        perror("error reading the command");
	save_history_to_file();
        exit(-1);           /* terminate with error code of -1 */
    }

    /* examine every character in the inputBuffer */
    for (i = 0; i < length; i++) {
        switch (inputBuffer[i]){
        case ' ':
        case '\t' :               /* argument separators */
            if(start != -1){
                args[ct] = &inputBuffer[start];    /* set up pointer */
                ct++;
            }
            inputBuffer[i] = '\0'; /* add a null char; make a C string */
            start = -1;
            break;

        case '\n':                 /* should be the final char examined */
            if (start != -1){
                args[ct] = &inputBuffer[start];
                ct++;
            }
            inputBuffer[i] = '\0';
            args[ct] = NULL; /* no more arguments to this command */
            break;

        case '&':
            *background = 1;
            inputBuffer[i] = '\0';
            break;

        default :             /* some other character */
            if (start == -1)
                start = i;
        }
    }
    args[ct] = NULL; /* just in case the input line was > 80 */
}

int main(void)
{
    char inputBuffer[MAX_LINE]; /* buffer to hold the command entered */
    int background;             /* equals 1 if a command is followed by '&' */
    char *args[MAX_LINE/2+1];   /* 80-character command line has 40 args max */
    pid_t pid; /*process id for fork() */
    int retCode; /*variable to hold child's return code */
    int isRCommand = 0; /*flag to track if r command*/
    char rCommand[MAX_LINE]; /*store actual command being repeated*/
    /*shell must reload previous commands from saved history file once you start the program.*/
    load_history_from_file();
    /*install signal handler using sigaction())*/
    struct sigaction handler;
    handler.sa_handler = handle_SIGINT;
    sigaction(SIGINT, &handler, NULL);

    while (1) {            /*program terminates normally inside setup */
        background = 0;
        isRCommand = 0;
        printf("COMMAND->");
        fflush(stdout);
        setup(inputBuffer, args, &background);       /* get next command */

        /*ignore empty lines (user pressed enter) */
        if (inputBuffer[0] == '\0' || inputBuffer[0] == '\n') {
            continue;
        }
        /*'r' or 'r x' command handling*/
        if (args[0] != NULL && strcmp(args[0], "r") == 0) {
            char recentCmd[MAX_LINE] = "";
            int found = 0;



            /*case 1: 'r' alone: repeat most recent command */
           if (args[1] == NULL) {
                if (history_index > 0) {
                    strcpy(recentCmd, history[(history_index - 1) % HISTORY_COUNT]);
                    found = 1;
                }
                /*case 2 'r x': search history for most recent command starting with x*/
            } else if (args[1] != NULL) {
                char target = args[1][0]; /*x letter to match*/
                /*search backwards through last 10 commands starting from most recent and look for a comand whose first non space character matches target letter*/
                for (int i = history_index - 1; i >= 0 && i >= history_index - HISTORY_COUNT; i--) {
                    int j = 0;
                    /*skipp any leading spaces in stored history entry */
                    while (history[i % HISTORY_COUNT][j] == ' ') {
                        j++;
                    }
                    /*if first non space char matches target letter, select it*/
                    if (history[i % HISTORY_COUNT][j] == target) {
                        strcpy(recentCmd, history[i % HISTORY_COUNT]);
                        found = 1;
                        break;
                    }
                }
            }
            /*if nothing matched, print error message*/
            if (!found) {
                printf("No matching command found.\n");
                fflush(stdout);
                continue;
            }
             /*echo command being repeated on screen */
            printf("%s\n", recentCmd);
            fflush(stdout);
            /*save repeated command for history */
            strcpy(rCommand, recentCmd);
            isRCommand = 1;
            /*clear out args before resuing for r command to prevent leftover arguments from last command */
            for (int j = 0; j < MAX_LINE / 2 + 1; j++) {

                 args[j] = NULL;
            }
            /*tokenize repeated command, the string from history is one long line so need to break it into individual args*/
            int i = 0;
            /*split repeated command into tokens separated by spaces, tabs, or newlines*/
            char *token = strtok(recentCmd, " \t\n");
            while (token != NULL && i < MAX_LINE / 2) {
                args[i++] = token; /*add current token into array*/
                token = strtok(NULL, " \t\n"); /*call strtok with Null to continue from where left off in same string*/
            }
            args[i] = NULL; /*last element must be NULL so execvp() knows where list ends*/


        }

        /*add command to history*/
        /*lab instructions: every executed command should be stored in history.
         * r and 'r x' commands are not stored literally but the actual repeated command is */
        if (isRCommand) {
            strncpy(history[history_index % HISTORY_COUNT], rCommand, MAX_LINE); /*copies rCommand into history using circular buffer */
            history[history_index % HISTORY_COUNT][MAX_LINE - 1] = '\0'; /*makes sure string ends with '\0'*/
            history_index++; /*moves index forward*/
            /*Otherwise add normal user typed command to history ignore blank lines*/
        } else if (inputBuffer[0] != '\n' && inputBuffer[0] != '\0') {
            inputBuffer[strcspn(inputBuffer, "\n")] = '\0'; /*ignore blank lines, then remove the newline at end of input*/
            strncpy(history[history_index % HISTORY_COUNT], inputBuffer, MAX_LINE); /*Copy command into history array*/
            history[history_index % HISTORY_COUNT][MAX_LINE - 1] = '\0';
            history_index++;
        }



        pid = fork(); /* (1)Fork a child process using fork() */
        if (pid < 0) {
            fprintf(stderr, "Fork failed"); /*Print error message */
	    save_history_to_file();
            exit(-1);
        }
        else if (pid == 0) {
        /* (2)Child process invoke execvp()*/
            if (execvp(args[0], args) == -1) {
                fprintf(stderr, "Error executing command\n");
                exit(1);
            }
        }
        else {
            /*Parent process */
            if (background == 0) {
                /*(3)parent wait for child to finish */
                waitpid(pid, &retCode, 0);
            }

        }
    }
        save_history_to_file();
        return 0; /*Otherwise returns to setup() function. */
}
 
